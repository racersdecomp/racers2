#include "speedconv.h"
#include "app.h"
#include "model.h"
#include "modelinstance.h"
#include "objectlist.h"

#include "memmanager.h"
#include "carbuilderwheel.h"
#include "file.h"
#include "unk679e34.h"
#include "camera.h"
#include "debug.h"
#include "d3dbuffer.h" // cSourceVertexBuffer (the per-mesh vertex header of the model file)
#include <math.h>

#include <string.h>

// 0x4a7230 (jmp thunk) / 0x4a7240: compiler-generated dynamic initialiser of this unit's copy of
// maths.h's DOUBLE_PI (0x58a16c, pi at 0x53544c). Not annotated.

// GLOBAL: LEGORACERS2 0x549bd8
float cModel::MipScreenSize = 0.2f;

// GLOBAL: LEGORACERS2 0x58a170
int cModel::NoMipping;

inline int cModel::IsVisible(float p_radius, const Vector* p_pos) const
{
	cCamera* camera = gpCurrentCamera;
	return camera->m_transCullingPlanes.IsSphereClipped(p_pos, p_radius);
}

inline int cModel::GetZOrder(float p_dist)
{
	return cRenderer::Instance()->GetZOrder(p_dist);
}

static inline void DrawMesh(cRenderer* p_renderer, cRenderObject* p_inst, cRenderGroup* p_mesh, int p_light)
{
	p_renderer->m_caches[0]->Add(tRenderGroup, p_inst, p_mesh, p_light);
}

// A mesh's world position: the instance position plus the group's per-mesh offset, built in a local and returned by
// value (the original copies the result once more; `pos = m_pos; pos += *offset` loses that). UNSURE-NAME: no PS2 symbol.
static inline Vector OffsetPosition(const cRenderObject& p_inst, const Vector* p_offset)
{
	Vector result;
	result.m_x = p_inst.m_pos.m_x;
	result.m_x += p_offset->m_x;
	result.m_y = p_offset->m_y + p_inst.m_pos.m_y;
	result.m_z = p_offset->m_z + p_inst.m_pos.m_z;
	return result;
}

// FUNCTION: LEGORACERS2 0x4a7250
void cModel::Render(cRenderObject& p_inst)
{
	Vector pos;
	p_inst.m_bit3 = IsVisible(m_radius, &p_inst.m_pos);

	int unk;
	if (p_inst.m_bounds) {
		unk = gpRenderer->GetZOrder(p_inst.GetCentreOffset());
	}
	else {
		unk = GetZOrder(p_inst.m_dist);
	}

	p_inst.m_owner->PreRenderFunc();

	int index = p_inst.m_projectedRadius < cModel::MipScreenSize;
	if (cModel::NoMipping == 1 && m_radius > 25.0f) {
		index = 0;
	}

	if (index >= m_numGroups) {
		index = m_numGroups - 1;
	}

	sModelGroup* group = &GetGroups()[index];

	if (p_inst.IsFading()) {
		if (m_pSortedDetail) {
			group = m_pSortedDetail;
		}

		cRenderGroup* mesh = group->GetRenderGroups();
		cRenderGroup* end = mesh + group->m_numMeshes;
		Vector* offset = group->m_pPositions;

		if (offset) {
			for (; mesh < end; mesh++, offset++) {
				pos = OffsetPosition(p_inst, offset);
				int light = gpRenderer->GetZOrder(gpCurrentCamera->GetZOrder(&pos));
				DrawMesh(gpRenderer, &p_inst, mesh, light);
			}
		}
		else {
			for (; mesh < end; mesh++) {
				DrawMesh(gpRenderer, &p_inst, mesh, unk);
			}
		}
	}
	else {
		cRenderGroup* mesh = group->GetRenderGroups();
		cRenderGroup* end = mesh + group->m_numMeshes;

		for (; mesh < end; mesh++) {
			if (gpRenderer->GetMaterial(mesh->m_material)->m_transparencyType) {
				DrawMesh(gpRenderer, &p_inst, mesh, unk);
			}
			else {
				cTextureBlend* layer = mesh->FUN_inline_GetLayers()->FUN_inline_FindBlend(0);
				int texture;
				if (!layer || (texture = layer->m_textureIndex) == -1) {
					texture = 0;
				}
				gpRenderer->m_caches[1]->Add(tRenderGroup, &p_inst, mesh, texture);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a74b0
int cCullingPlanes::IsSphereClipped(const Vector* p_pos, float p_radius)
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

// The radius goes through a by-value float parameter (X6): the original copies it through a stack slot, so
// this was an inline in the original (op64 restored; name UNSURE).
inline void SetupObjectLights(cRenderObject* p_inst, float p_radius, int p_unk, cActiveLights& p_result)
{
	gpRenderer->SetupLights(p_inst->GetCentreOffset(), p_radius, p_unk, p_result);
}

// FUNCTION: LEGORACERS2 0x4a7510
void cModel::RenderDirectly(cRenderObject& p_obj) const
{
	int visible = IsVisible(m_radius, &p_obj.m_pos);

	p_obj.m_owner->PreRenderFunc();

	int index = p_obj.m_projectedRadius < cModel::MipScreenSize;
	if (cModel::NoMipping == 1 && m_radius > 25.0f) {
		index = 0;
	}

	if (index >= m_numGroups) {
		index = m_numGroups - 1;
	}
	sModelGroup* group = &GetGroups()[index];
	gpRenderer->m_pLastRenderObject = &p_obj;

	gpRenderer->SetWorldMatrix(&p_obj.m_rot, &p_obj.m_pos);

	if (p_obj.m_bounds) {
		SetupObjectLights(&p_obj, m_bounds->m_radius, m_globalLight, p_obj.m_lights);
	}
	else {
		gpRenderer->SetupLights(&p_obj.m_pos, p_obj.m_pModel->m_radius, m_globalLight, p_obj.m_lights);
	}

	cRenderGroup* mesh;
	cRenderGroup* end;
	if (p_obj.IsFading()) {
		if (m_pSortedDetail) {
			group = m_pSortedDetail;
		}

		mesh = group->GetRenderGroups();
		end = mesh + group->m_numMeshes;

		for (; mesh < end; mesh++) {
			mesh->SetNoClipping(!visible);

			cMaterial* material = gpRenderer->GetMaterial(mesh->m_material);
			eTransparencyType blended = material->m_transparencyType;
			float opacity = material->m_transparency;
			material->m_transparencyType = tAdditiveAlpha;

			float alpha = p_obj.m_fade;
			if (blended == tAdditiveAlpha) {
				alpha = 1.0f - (1.0f - opacity) * (1.0f - alpha);
			}

			material->m_transparency = alpha;
			gpRenderer->ProcessAndRenderGeometry(*mesh);
			material->m_transparency = opacity;
			material->m_transparencyType = blended;
		}
	}
	else {
		mesh = group->GetRenderGroups();
		end = mesh + group->m_numMeshes;

		for (; mesh < end; mesh++) {
			mesh->SetNoClipping(!visible);

			if (!p_obj.m_bit4) {
				gpRenderer->ProcessAndRenderGeometry(*mesh);
			}
			else {
				if (p_obj.m_bit5 == 1) {
					gpRenderer->ProcessAndRenderGeometry(*mesh);
				}

				cTextureBlends saved;
				int material = p_obj.m_materialIndex;
				int oldMaterial;
				if (material != -1) {
					oldMaterial = mesh->m_material;
					mesh->m_material = material;
				}

				if (p_obj.HasLayer()) {
					saved = *mesh->FUN_inline_GetLayers();
					mesh->FUN_inline_GetLayers()->m_effects = 0;
					mesh->FUN_inline_GetLayers()->m_numEffects = 0;
					mesh->FUN_inline_GetLayers()->m_numCoords = 1;
					mesh->FUN_inline_GetLayers()->FUN_inline_Add(p_obj.m_textureBlend);
					gpRenderer->CreateRenderSetup(*mesh);
				}

				gpRenderer->ProcessAndRenderGeometry(*mesh);

				if (p_obj.HasLayer()) {
					*mesh->FUN_inline_GetLayers() = saved;
				}

				if (material != -1) {
					mesh->m_material = oldMaterial;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a7900
int sModelCacheEntry::IsModelSame(const char* p_name)
{
	if (!cApplication::GetApp()->IsEditor()) {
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

	if (m_pCollData) {
		cCollisionSystem::FreeMemory(m_pCollData);
		m_pCollData = 0;
	}

	SetShadowable(0, 0, 1);

	if (m_pRenderSkin) {
		delete m_pRenderSkin;
		m_pRenderSkin = 0;
	}

	if (GetGroups()) {
		for (int i = m_numGroups - 1; i >= 0; i--) {
			GetGroups()[i].Delete();
		}

		delete GetGroups();
	}

	cRenderer::Instance()->DeletePlatformSpecificGeometry(this);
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

	if (m_pPositions) {
		delete m_pPositions;
		m_pPositions = 0;
	}

	m_numMeshes = 0;
}

// FUNCTION: LEGORACERS2 0x4a7cc0
cRenderGroup::~cRenderGroup()
{
	if (m_pBumpData) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_pBumpData);
	}

	if (m_pPrimitiveBuffer) {
		m_pPrimitiveBuffer->Delete();
	}

	if (m_pVertexBuffer) {
		m_pVertexBuffer->Delete();
	}
}

// FUNCTION: LEGORACERS2 0x4a7d00
void cModel::ResetCollData(cCollisionShell* p_data, unsigned int p_size)
{
	if (m_pCollData) {
		cCollisionSystem::FreeMemory(m_pCollData);
	}

	m_pCollData = p_data;
	m_collDataLen = p_size;
}

inline int ReadChunkHeader(cFile* p_file, int* p_tag, unsigned int* p_size)
{
	return p_file->Read(p_tag, 4, 1) && *p_tag && p_file->Read(p_size, 4, 1);
}

// FUNCTION: LEGORACERS2 0x4a7d40
cModel* cModel::Read(const char* p_name, int p_collision, int p_unique, int p_unk)
{
	cModel* model;
	if (!p_unique && (model = ModelTracker.GetLoadedModelPointer(p_name)) != 0) {
		ModelTracker.AddNewReference(model);
		return model;
	}

	model = new cModel;

	int result;
	cFile file(p_name, tFileRead, &result);
	if (!result) {
		return 0;
	}

	cRenderer::Instance()->SetDelayedTextureLoading(1);
	model->ReadModel(p_name, file, p_unique, p_unk);

	int regenerate = 0;
	int tag;
	unsigned int size;
	while (ReadChunkHeader(&file, &tag, &size)) {
		switch (tag) {
		case 0x30414853:
			model->ReadShadowInfo(file, 0x30414853, size);
			break;
		case 0x304e4b53:
			model->m_pRenderSkin = new cRenderSkin(model, file);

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
				if (!model->ReadCollisionData(file, 0x444c4f43, size)) {
					regenerate = 1;
				}
			}
			else {
				file.SeekCurrent(size);
			}
			break;
		default:
			file.SeekCurrent(size);
			break;
		}
	}

	file.CloseFile();
	cRenderer::Instance()->SetDelayedTextureLoading(0);
	model->FinaliseRenderGroups();

	if (regenerate) {
		MyPrintf("Regenerate Collision for Model %s.", p_name);
		cApplication::GetApp()->RegenerateCollisionData(p_name, model);
	}

	if (!p_unique) {
		ModelTracker.StoreNewModel(model, p_name);
	}

	return model;
}

// FUNCTION: LEGORACERS2 0x4a80c0
int cModel::ReadCollisionData(cFile& p_file, unsigned int p_tag, int p_size)
{
	ResetCollData(0, 0);
	if (p_tag != 0x444c4f43) {
		return 0;
	}

	m_collDataLen = p_size;
	if (p_size == 0) {
		m_pCollData = 0;
		return 2;
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_pCollData = (cCollisionShell*) mm->GetMemory(m_collDataLen, "New Collision Data");
	p_file.Read(m_pCollData, m_collDataLen, 1);
	return cCollisionSystem::FixUpPointers(m_pCollData) != 0;
}

// Info read before the indices of a mesh (MDL1 and later).
struct sModelIndexInfo {
	int m_unk0x00;
	ePrimitiveType m_type;  // PS2 ePrimitiveType
	int m_count; // number of indices
};

// A bitmap entry of the model file.
// SIZE 0x108
struct sModelBitmap {
	char m_name[0x100]; // 0x000
	int m_type;         // 0x100
	int m_shared;       // 0x104 index of the bitmap this one shares with (itself: none)
};


// The box of a model as stored in the file: two opposite corners and the translation applied after
// the rotation about y.
struct sModelBoundsRecord {
	Vector m_min;         // 0x00
	Vector m_max;         // 0x0c
	Vector m_translation; // 0x18
};

// Builds the eight corners, the centre and the radius from a box rotated by the matrix and translated.
inline void cBoundingBox::SetFromBox(const Vector& p_min, const Vector& p_max, const Matrix& p_matrix, const Vector& p_translation)
{
	m_corners[0] = Vector(p_min.m_x, p_max.m_y, p_min.m_z);
	m_corners[1] = Vector(p_min.m_x, p_min.m_y, p_min.m_z);
	m_corners[2] = Vector(p_max.m_x, p_max.m_y, p_min.m_z);
	m_corners[3] = Vector(p_max.m_x, p_min.m_y, p_min.m_z);
	m_corners[4] = Vector(p_min.m_x, p_max.m_y, p_max.m_z);
	m_corners[5] = Vector(p_min.m_x, p_min.m_y, p_max.m_z);
	m_corners[6] = Vector(p_max.m_x, p_max.m_y, p_max.m_z);
	m_corners[7] = Vector(p_max.m_x, p_min.m_y, p_max.m_z);

	for (int i = 0; i < 8; i++) {
		m_corners[i] *= p_matrix;
		m_corners[i] += p_translation;
	}

	m_centre = m_corners[6];
	m_centre -= m_corners[1];
	m_centre *= 0.5f;
	// original: the CRT's sqrt on the squared length, not GetLength(), whose extra inline levels move the group loop's loads.
	m_radius = m_centre.GetLengthSquared() > 0.0f ? (float) sqrt(m_centre.GetLengthSquared()) : 0.0f;
	m_centre += m_corners[1];
	CalculateCircular();
}

// Sets the bounding box from the file's record and its rotation about y.
inline void cModel::SetBounds(const sModelBoundsRecord& p_box, float p_angle)
{
	Matrix matrix;
	matrix.RotAnglesToMatrix(Vector(0.0f, p_angle, 0.0f));
	m_bounds->SetFromBox(p_box.m_min, p_box.m_max, matrix, p_box.m_translation);
}

// The lowest channel (0..3) no layer uses; raises the channel count to cover it.
// The vertex buffer is passed by reference (crp1): the virtual call then goes through a copy of the call result in
// ecx while the member store reads eax (CRP-1, notes/workers/crp1.md).
static inline void FillVertices(cVertexBuffer* const& p_buffer, cSourceVertexBuffer* p_header)
{
	p_buffer->AddVertices(*p_header, 0);
}

// The geometry chunk (GEO0 / GEO1): the detail levels and their render groups. UNSURE-NAME (no PS2 symbol: MW inlines it).
// An inline member working on ReadModel's own locals (references) - op91, c2replay force --inltrace: the original refuses
// the sModelGroup and cRenderGroup ctors inside the expanded new[] iterators, which no flat ReadModel can give for any
// size (op90); this body's share (~580-680) does, and the references keep the totals / tag / streamed flag in
// ReadModel's frame (zeroed at entry, as the original; by-value copies add a stack slot, 93.12).
inline void cModel::ReadGeometry(cFile* file, int& geoTag, int& streamed, int p_unique, int& totalVertices, int& totalMeshes)
{
	file->Read(&m_numGroups, 4, 1);
	FUN_inline_AllocGroups(m_numGroups);

	int group;
	for (group = 0; group < m_numGroups; group++) {
		int numMeshes;
		if (geoTag == 0x314f4547) {
			file->Read(&m_groups[group], 0x14, 1);
			numMeshes = m_groups[group].m_numMeshes;
			if (m_groups[group].m_pPositions != 0) {
				m_groups[group].m_pPositions = new Vector[numMeshes];
				file->Read(m_groups[group].m_pPositions, numMeshes * 0xc, 1);
			}
		}
		else {
			file->Read(&numMeshes, 4, 1);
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

			file->Read(mesh, 0x3c, 1);
			mesh->m_pBumpData = 0;
			mesh->m_pVertexBuffer = 0;
			mesh->m_pPrimitiveBuffer = 0;

			for (j = 0; j < mesh->m_layers.m_numEffects; j++) {
				cTextureBlend* layer = &mesh->m_layers.m_blends[j];
				int id = layer->m_effect;
				if (gpRenderer->DoesMapTypeModifyVertices(id) == 1) {
					usesLayers = 1;
				}
				if (layer->m_textureIndex != -1) {
					layer->m_textureIndex = (short) m_resources.GetTexture(layer->m_textureIndex);
				}
			}
			if (usesLayers == 1) {
				unique = 1;
			}

			mesh->m_material = (short) m_resources.GetMaterial(mesh->m_material);

			for (j = 0; j < mesh->m_layers.m_numEffects; j++) {
				int id = mesh->m_layers.m_blends[j].m_effect;
				if (gpRenderer->DoesMapTypeHaveCoordSet(id) == 0) {
					mesh->m_layers.m_blends[j].m_coordIndex = 0xf;
				}
			}

			short count = mesh->m_layers.m_numEffects;
			int maxValue = 0;
			for (short k = 0; k < count; k++) {
				int value = mesh->m_layers.m_blends[k].m_coordIndex & 0xf;
				if (value != 0xf && value > maxValue) {
					maxValue = value;
				}
			}
			mesh->m_layers.m_numCoords = (unsigned char) (maxValue + 1);

			for (j = 0; j < mesh->m_layers.m_numEffects; j++) {
				cTextureBlend* layer = &mesh->m_layers.m_blends[j];
				int value = 0;
				if (gpRenderer->DoesMapTypeHaveCoordSet(layer->m_effect) == 1) {
					value = layer->m_coordIndex & 0xf;
					if (value == 0xf) {
						value = mesh->m_layers.GetFreeCoordIndex();
					}
				}
				layer->m_coordIndex = (unsigned char) value;
			}

			// The vertices
			cSourceVertexBuffer header; // PS2: a cSourceVertexBuffer local (Models.cpp instantiates its destructor)
			header.m_numVertices = 0;
			header.m_data = 0;
			file->Read(&header, 0x28, 1);
			if (streamed == 1) {
				file->SeekCurrent(header.m_numVertices * header.m_stride);
				mesh->m_pVertexBuffer = 0;
				header.m_data = 0;
				header.m_owned = 0;
			}
			else {
				int stride = header.m_stride;
				cMemorySystem* mm = cMemorySystem::GetMemorySys();
				header.m_data = (char*) mm->GetMemoryHigh(header.m_numVertices * stride, "Temporary vertex buffer");
				header.m_owned = 0;
				file->Read(header.m_data, header.m_numVertices * header.m_stride, 1);
				unsigned int mask = mesh->m_layers.m_effects;
				unsigned int format = gpRenderer->GetAdditionalVertexFlags(mask);
				cSourceVertexBuffer* vh = &header;
				totalVertices += vh->m_numVertices;
				mesh->m_pVertexBuffer = gpRenderer->CreateVertexBuffer(header.m_format | format, header.m_numVertices, (signed char) mesh->m_layers.m_numCoords, unique);
				FillVertices(mesh->m_pVertexBuffer, &header);
				mm = cMemorySystem::GetMemorySys();
				mm->FreeMemory(header.m_data);
			}

			// The indices
			ePrimitiveType type;
			int numIndices;
			if (m_magic >= 0x314c444d) {
				sModelIndexInfo info;
				file->Read(&info, 0xc, 1);
				type = info.m_type;
				numIndices = info.m_count;
				switch (type) {
				case tTriangleListPrimitive:
					mesh->m_numFaces = (unsigned short) (numIndices / 3);
					break;
				case tTriangleStripPrimitive:
				case tTriangleFanPrimitive:
					mesh->m_numFaces = (unsigned short) (numIndices - 2);
					break;
				case tLineListPrimitive:
					mesh->m_numFaces = (unsigned short) (numIndices / 2);
					break;
				case tLineStripPrimitive:
					mesh->m_numFaces = (unsigned short) (numIndices - 1);
					break;
				case tPointListPrimitive:
					mesh->m_numFaces = (unsigned short) numIndices;
					break;
				}
			}
			else {
				int count;
				file->Read(&type, 4, 1);
				switch (type) {
				case tTriangleListPrimitive:
					count = (unsigned short) mesh->m_numFaces * 3;
					break;
				case tTriangleStripPrimitive:
				case tTriangleFanPrimitive:
					count = (unsigned short) mesh->m_numFaces + 2;
					break;
				case tLineListPrimitive:
					count = (unsigned short) mesh->m_numFaces << 1;
					break;
				case tLineStripPrimitive:
					count = (unsigned short) mesh->m_numFaces + 1;
					break;
				case tPointListPrimitive:
					count = (unsigned short) mesh->m_numFaces;
					break;
				}
				numIndices = count;
			}

			if (streamed == 1) {
				int handle = gpRenderer->GetPlatformSpecificGeometry(m_pPlatformSpecificGeometry, group, meshIndex);
				file->SeekCurrent(numIndices * 2);
				cPrimitiveBuffer* indexBuffer = gpRenderer->CreatePrimitiveBuffer(tPlatformSpecificPrimitive, 0);
				mesh->m_pPrimitiveBuffer = indexBuffer;
				indexBuffer->m_vertexIndices = (unsigned short*) handle;
			}
			else {
				cPrimitiveBuffer* indexBuffer = gpRenderer->CreatePrimitiveBuffer(type, numIndices);
				mesh->m_pPrimitiveBuffer = indexBuffer;
				if (indexBuffer->Open(0, numIndices, 1) == 1) {
					indexBuffer->AddIndicesFromFile(*file, numIndices);
					indexBuffer->Close(1, 1);
				}
			}

			gpRenderer->FinaliseRenderGroup(*mesh);
			if (mesh->m_layers.m_effects & (1 << tMapTypeBump)) {
				m_globalLight = 1;
			}
			// ~cSourceVertexBuffer frees the data if it still owns it
		}
	}
}

// Reads the model (MDL0 / MDL1 / MDL2) from the file: header, bounds, the bitmap and material
// tables, then the geometry groups with their meshes (vertex and index buffers).
// FUNCTION: LEGORACERS2 0x4a8140
void cModel::ReadModel(const char* p_name, cFile& p_file, int p_unique, int p_unk)
{
	cFile* file = &p_file;
	int streamed = 0;
	int totalVertices = 0; // the load totals: read only by the compiled-out report at the end
	int totalMeshes = 0;
	int numBitmaps;
	int numMaterials;
	int geoTag;
	int chunkSize;
	int i;
	int bitmapIndex;

	file->Read(&m_magic, 4, 1);
	// Constant first (fx44, measured: `m_magic >= k` 98.02, `m_magic > k - 1` 99.81, this spelling 100).
	if (0x314c444d <= m_magic) {
		file->Read(&chunkSize, 4, 1);
	}

	file->Read(&m_unitInertiaTensor, 0xc, 1);
	file->Read(&m_radius, 4, 1);

	if (m_magic >= 0x314c444d) {
		int boundsFlag;
		file->Read(&m_allowFading, 4, 1);
		file->Read(&boundsFlag, 4, 1);
		if (boundsFlag != 0) {
			m_bounds = new cBoundingBox;

			sModelBoundsRecord box;
			float angle;
			file->Read(&box, 0x24, 1);
			file->Read(&angle, 4, 1);

			SetBounds(box, angle);
		}

		char skip[0x40];
		file->Read(skip, 0x40, 1);
	}
	else {
		m_allowFading = 0;
	}

	// Bitmaps: names and flags, loaded through the renderer.
	file->Read(&numBitmaps, 4, 1);
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	sModelBitmap* bitmaps = (sModelBitmap*) mm->GetMemoryHigh(numBitmaps * 0x108, "Temporary model bitmaps");
	mm = cMemorySystem::GetMemorySys();
	int* indices = (int*) mm->GetMemoryHigh(numBitmaps * 4, "Temporary model bitmap indices");
	file->Read(bitmaps, numBitmaps * 0x108, 1);

	for (bitmapIndex = 0; bitmapIndex < numBitmaps; bitmapIndex++) {
		// the renderer accessor (object loaded before the argument; the one later inline site the SetBounds cut needs, op91)
		if (cRenderer::Instance()->IsEffectAvailable(bitmaps[bitmapIndex].m_type) == 1) {
			if (bitmaps[bitmapIndex].m_shared == bitmapIndex) {
				indices[bitmapIndex] = gpRenderer->LoadTexture(bitmaps[bitmapIndex].m_name, bitmaps[bitmapIndex].m_type, -1, 1, 1);
			}
			else {
				indices[bitmapIndex] = gpRenderer->LoadTexture(bitmaps[bitmapIndex].m_name, bitmaps[bitmapIndex].m_type, indices[bitmaps[bitmapIndex].m_shared], 1, 1);
			}
		}
		else {
			indices[bitmapIndex] = -1;
		}
	}

	file->Read(&numMaterials, 4, 1);
	m_resources.Initialise(numBitmaps, numMaterials);
	for (i = 0; i < numBitmaps; i++) {
		m_resources.SetTexture(i, indices[i]);
	}

	cMemorySystem::GetMemorySys()->FreeMemory(indices);
	cMemorySystem::GetMemorySys()->FreeMemory(bitmaps);

	// Materials
	for (i = 0; i < numMaterials; i++) {
		sMaterialParams params;
		sMaterialInfo material;
		if (m_magic >= 0x324c444d) {
			file->Read(&material, 0x58, 1);
		}
		else {
			file->Read(&params, 0x1c, 1);
			material.Convert(params);
		}
		int id = gpRenderer->LoadMaterial(material, 1);
		m_resources.SetMaterial(i, id);
	}

	// Old-format files default the geometry tag. The tag test ends before the streamed-geometry test (two ifs, fx44): c2
	// then parks the default block in the hole after the streamed arm, as the original.
	if (m_magic >= 0x314c444d) {
		file->Read(&geoTag, 4, 1);
		file->Read(&chunkSize, 4, 1);
	}
	else {
		geoTag = 0x304f4547;
	}
	if (geoTag == 0x30473250) {
		if (gpRenderer->InitialisePlatformSpecificGeometry(file, this, 0x30473250, chunkSize, p_unique, p_unk) != 0) {
			streamed = 1;
			file->Read(&geoTag, 4, 1);
			file->Read(&chunkSize, 4, 1);
		}
		else {
			file->SeekCurrent(chunkSize);
			file->Read(&geoTag, 4, 1);
			file->Read(&chunkSize, 4, 1);
		}
	}

	if (geoTag == 0x304f4547 ||geoTag == 0x314f4547) {
		ReadGeometry(file, geoTag, streamed, p_unique, totalVertices, totalMeshes);
	}

	m_pSortedDetail = FUN_inline_FindGroup(tGeometrySortedDetail);

	// match-only DEAD-DEBUG-PAD (op91; policy cfs1, user 2026-12-08): the compiled-out load report of the model.
	// THE BLOCK IS SIZE-FITTED: its statements (and their count) are chosen to reach the F.size window below, not recovered
	// from the original; the text and the choice of printed members are a plausible reconstruction only (user 2026-12-15).
	// Evidence that ReadModel had one: p_name is never used and the vertex / mesh totals are summed but never read, in
	// the PC and the PS2 build alike (PS2 0x20ae70 never reads a1 and keeps the zeroed totals); a dead block's string
	// literals are not emitted (op91 probe), so the exe cannot show its text. The statements are a reconstruction. What
	// the bytes fix (op91, c2replay force --inltrace): dead code emits nothing but counts toward ReadModel's F.size; the
	// original needs F.size in about [1836, 1960) IL (without this block 1061) for the SetBounds cut (SetFromBox
	// expanded, only its first Vector(x,y,z) inlined) and for the ReadGeometry share that refuses the sModelGroup /
	// cRenderGroup ctors. No inline callees inside (RULE DEAD-CALL-SITES): MyPrintf (out of line) and member reads only.
	if (0) {
		MyPrintf("Model %s: format %c, radius %f, fading %d", p_name, (char) (m_magic >> 24), m_radius, m_allowFading);
		if (m_bounds) {
			MyPrintf("  bounds centre (%f, %f, %f) radius %f", m_bounds->m_centre.m_x, m_bounds->m_centre.m_y,
				m_bounds->m_centre.m_z, m_bounds->m_radius);
			for (int corner = 0; corner < 8; corner++) {
				MyPrintf("  corner %d (%f, %f, %f)", corner, m_bounds->m_corners[corner].m_x, m_bounds->m_corners[corner].m_y,
					m_bounds->m_corners[corner].m_z);
			}
		}
		MyPrintf("  %d textures, %d materials", m_resources.NumTextureIndices, m_resources.m_numMaterialIndices);
		for (int texture = 0; texture < m_resources.NumTextureIndices; texture++) {
			MyPrintf("    texture %d: id %d", texture, m_resources.m_indices[texture]);
		}
		for (int material = 0; material < m_resources.m_numMaterialIndices; material++) {
			MyPrintf("    material %d: id %d", material, m_resources.m_indices[m_resources.NumTextureIndices + material]);
		}
		MyPrintf("  global light %d, sorted detail %p, platform geometry %x", m_globalLight, m_pSortedDetail,
			m_pPlatformSpecificGeometry);
		MyPrintf("  %d detail levels, %d meshes, %d vertices, streamed %d", m_numGroups, totalMeshes, totalVertices, streamed);
		for (int level = 0; level < m_numGroups; level++) {
			sModelGroup* detail = &m_groups[level];
			MyPrintf("  detail level %d: type %d, max edge %d, %d meshes", level, detail->m_type, detail->m_maxEdgeLength,
				detail->m_numMeshes);
			for (int index = 0; index < detail->m_numMeshes; index++) {
				cRenderGroup* rg = &detail->m_meshes[index];
				MyPrintf("    mesh %d: material %d, %d faces, %d layers, %d coord sets, effects %x", index, rg->m_material,
					rg->m_numFaces, rg->m_layers.m_numEffects, rg->m_layers.m_numCoords, rg->m_layers.m_effects);
				MyPrintf("      %d vertices, vertex buffer %p, index buffer %p, bump data %p", rg->m_numVertices,
					rg->m_pVertexBuffer, rg->m_pPrimitiveBuffer, rg->m_pBumpData);
				if (detail->m_pPositions) {
					MyPrintf("      at (%f, %f, %f)", detail->m_pPositions[index].m_x, detail->m_pPositions[index].m_y,
						detail->m_pPositions[index].m_z);
				}
				for (int layer = 0; layer < rg->m_layers.m_numEffects; layer++) {
					cTextureBlend* blend = &rg->m_layers.m_blends[layer];
					MyPrintf("      layer %d: effect %d, texture %d, coords %d, tiling %d", layer, blend->m_effect,
						blend->m_textureIndex, blend->m_coordIndex, blend->m_tilingInfo);
				}
			}
		}
		if (m_pSortedDetail) {
			MyPrintf("  sorted detail level: type %d, %d meshes", m_pSortedDetail->m_type, m_pSortedDetail->m_numMeshes);
		}
		MyPrintf("End of model %s", p_name);
	}
}

// FUNCTION: LEGORACERS2 0x4a9020
void cModel::FinaliseRenderGroups()
{
	for (int i = 0; i < m_numGroups; i++) {
		cRenderGroup* mesh = GetGroups()[i].GetRenderGroups();
		int count = GetGroups()[i].m_numMeshes;
		for (int j = 0; j < count; j++) {
			gpRenderer->FinaliseRenderGroup(*mesh);
			mesh++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a9070
cModel& cModel::operator=(const cModel& p_other)
{
	FUN_inline_Memcpy(this, &p_other, 0x48);

	if (m_bounds) {
		m_bounds = new cBoundingBox;
		FUN_inline_Memcpy(m_bounds, p_other.m_bounds, 0x74);
	}

	m_resources.Reset();

	int i;
	FUN_inline_AllocGroups(m_numGroups);

	// The group / mesh pointers are read through the header accessors (op117: these are the inline sites op66's
	// INLINE-PAD x10 stood for; they leave the sModelGroup and cRenderGroup ctors refused as in the original).
	for (i = 0; i < m_numGroups; i++) {
		GetGroups()[i].m_numMeshes = p_other.GetGroups()[i].m_numMeshes;
		GetGroups()[i].m_meshes = new cRenderGroup[GetGroups()[i].m_numMeshes];

		cRenderGroup* from = p_other.GetGroups()[i].GetRenderGroups();
		cRenderGroup* to = GetGroups()[i].GetRenderGroups();
		for (int j = 0; j < GetGroups()[i].m_numMeshes; j++) {
			*to++ = *from++;
		}
	}

	if (m_shadow) {
		m_shadow = new sShadowInfo;
		*m_shadow = *p_other.m_shadow;
	}

	if (m_pCollData && m_collDataLen > 0) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		m_pCollData = (cCollisionShell*) mm->GetMemory(m_collDataLen, "New Collision Data");
		FUN_inline_Memcpy((void*) m_pCollData, (void*) p_other.m_pCollData, m_collDataLen);
		cCollisionSystem::FixUpPointers(m_pCollData);
		return *this;
	}

	m_pCollData = 0;
	m_collDataLen = 0;
	return *this;
}

// A new vertex buffer with the format and size of the group's buffer. The member is read at each use
// through p_group inside the helper: the inlined parameter is a separate value-numbering base, so the caller's
// earlier read of m_unk0x0c is not reused and each call site loads it afresh (LOAD-REMAT, lrm1).
static inline cVertexBuffer* NewVertexBufferLike(cRenderGroup* p_group, int p_unique)
{
	return gpRenderer->CreateVertexBuffer(p_group->m_pVertexBuffer->GetFlags(), p_group->m_pVertexBuffer->GetNumVertices(), p_group->m_pVertexBuffer->GetNumTextureCoords(), p_unique);
}

// The same, keeping the buffer's own m_unk0x04.
static inline cVertexBuffer* CloneVertexBuffer(cRenderGroup* p_group)
{
	return gpRenderer->CreateVertexBuffer(
		p_group->m_pVertexBuffer->GetFlags(), p_group->m_pVertexBuffer->GetNumVertices(), p_group->m_pVertexBuffer->GetNumTextureCoords(),
		p_group->m_pVertexBuffer->m_modifiable
	);
}

// The number of indices written so far.
static inline int GetNumStoredIndices(const cPrimitiveBuffer* p_buffer)
{
	return p_buffer->m_currentIndices - p_buffer->m_vertexIndices;
}

// FUNCTION: LEGORACERS2 0x4a9300
cRenderGroup& cRenderGroup::CopyWithOffset(const cRenderGroup& p_other, const Vector& p_offset)
{
	FUN_inline_Memcpy(this, &p_other, 0x3c);

	if (m_pVertexBuffer) {
		if (AbsBits(-p_offset.m_x) <= 0.0001f && AbsBits(-p_offset.m_y) <= 0.0001f &&
			AbsBits(-p_offset.m_z) <= 0.0001f) {
			m_pVertexBuffer = CloneVertexBuffer(this);
			m_pVertexBuffer->AddVertices(*p_other.m_pVertexBuffer, 0);
		}
		else {
			m_pVertexBuffer = NewVertexBufferLike(this, 1);
			m_pVertexBuffer->AddVertices(*p_other.m_pVertexBuffer, 0);

			if (m_pVertexBuffer->Open(0, m_pVertexBuffer->GetNumVertices(), 0, 0) == 1) {
				cVertexBuffer* pVertexBuffer = m_pVertexBuffer;
				pVertexBuffer->SetVertex(0);
				for (int i = 0; i < m_pVertexBuffer->GetNumVertices(); i++) {
					Vector* v = m_pVertexBuffer->GetVector();
					v->m_x += p_offset.m_x;
					v->m_y += p_offset.m_y;
					v->m_z += p_offset.m_z;
					m_pVertexBuffer->SetNextVertex();
				}
				m_pVertexBuffer->Close(1);
			}

			m_pVertexBuffer->SetModifiable(m_pVertexBuffer->m_modifiable);
		}
	}

	if (m_pPrimitiveBuffer) {
		int count = p_other.m_pPrimitiveBuffer->m_maxIndices;
		ePrimitiveType fmt = p_other.m_pPrimitiveBuffer->m_primitiveType; // named before the call (ilsolve name, b367)
		m_pPrimitiveBuffer = gpRenderer->CreatePrimitiveBuffer(fmt, count);
		if (m_pPrimitiveBuffer->Open(0, GetNumStoredIndices(p_other.m_pPrimitiveBuffer), 1) == 1) {
			const unsigned short* indices = p_other.m_pPrimitiveBuffer->m_vertexIndices;
			m_pPrimitiveBuffer->FUN_inline_AddIndices(indices, GetNumStoredIndices(p_other.m_pPrimitiveBuffer));
			m_pPrimitiveBuffer->Close(1, 1);
		}
	}

	if (m_pBumpData) {
		m_pBumpData = 0;
	}

	gpRenderer->FinaliseRenderGroup(*this);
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
		int count = GetGroups()[i].m_numMeshes;
		cRenderGroup* mesh = GetGroups()[i].GetRenderGroups();
		for (int j = 0; j < count; j++) {
			for (int k = mesh->FUN_inline_GetLayers()->m_numEffects - 1; k >= 0; k--) {
				if (p_old == -1 || mesh->FUN_inline_GetLayers()->m_blends[k].m_textureIndex == p_old) {
					mesh->FUN_inline_GetLayers()->m_blends[k].m_textureIndex = p_new;
				}
			}
			mesh++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a9630
void cModel::SetShadowable(int p_a, const char* p_b, int p_c)
{
	if (p_a) {
		if (!gpRenderer->UsesShadowVolumes()) {
			p_c = 0;
		}
		ProduceShadowInfo(p_c, p_b);
		if (p_c == 1) {
			m_globalLight = 1;
		}
	}
	else {
		DeleteShadowInfo();
	}
}

// FUNCTION: LEGORACERS2 0x4a9680
void cModel::RenderShadowVolume(cRenderObject& p_instance) const
{
	if (m_shadow) {
		if (gpCurrentCamera->m_transCullingPlanes.IsSphereInside(&p_instance.m_pos, m_radius + 50.0f)) {
			cRenderer* renderer = gpRenderer;
			renderer->m_caches[2]->Add(tRenderObject, &p_instance, 0, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4a9710
void cModelResources::Initialise(int p_count0, int p_count1)
{
	NumTextureIndices = p_count0;
	m_numMaterialIndices = p_count1;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_indices = (short*) mm->GetMemory((m_numMaterialIndices + NumTextureIndices) * sizeof(short), "Model resources");
}

// FUNCTION: LEGORACERS2 0x4a9750
void cModelResources::Shutdown()
{
	if (m_indices) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_indices);
	}

	Reset();
}

// FUNCTION: LEGORACERS2 0x4a9770
void cModelResources::UnloadResources()
{
	if (m_indices) {
		int i;
		for (i = m_numMaterialIndices - 1; i >= 0; i--) {
			gpRenderer->UnloadMaterial(GetMaterial(i));
		}

		for (i = NumTextureIndices - 1; i >= 0; i--) {
			gpRenderer->UnloadTexture(GetTexture(i), 1);
		}

		m_numMaterialIndices = 0;
		NumTextureIndices = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4a97d0
void cModelResources::Reset()
{
	m_indices = 0;
	m_numMaterialIndices = 0;
	NumTextureIndices = 0;
}

// FUNCTION: LEGORACERS2 0x4a97e0
int cModelResources::GetTexture(int p_index) const
{
	return m_indices[p_index];
}

// FUNCTION: LEGORACERS2 0x4a97f0
int cModelResources::GetMaterial(int p_index) const
{
	return m_indices[NumTextureIndices + p_index];
}

// FUNCTION: LEGORACERS2 0x4a9810
void cModelResources::SetTexture(int p_index, int p_id)
{
	m_indices[p_index] = (short) p_id;
}

// FUNCTION: LEGORACERS2 0x4a9830
void cModelResources::SetMaterial(int p_index, int p_id)
{
	m_indices[NumTextureIndices + p_index] = (short) p_id;
}
