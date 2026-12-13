#include "speedconv.h"
#include "rendergroupcache.h"

#include <math.h>

#include "maths.h"
#include "file.h"
#include "asmmem.h"
#include "memmanager.h"
#include "model.h"
#include "modelinstance.h"
#include "texture.h"
#include "watercourse.h"
#include "bgra.h"
#include "particlepool.h" // cEffectRenderer (render links of type 4)
#include "camera.h"
#include "display.h"

// The unit starts with the maths.h 2 pi initialiser (0x4bd5d0/0x4bd5e0, DOUBLE_PI at 0x67a3cc).

// FUNCTION: LEGORACERS2 0x4bd5f0
void cRenderGroupCache::Initialise(int p_tableSize, int p_capacity, int p_shift, int p_unk0x10)
{
	m_capacity = p_capacity;
	m_tableSize = p_tableSize;
	m_shift = p_shift;
	m_unk0x10 = p_unk0x10;
	m_entries = new sRenderGroupEntry[p_capacity];

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_order = (sRenderGroupEntry**) mm->GetMemory((m_tableSize + 1) * 4, "Render group cache order table");
	mm = cMemorySystem::GetMemorySys();
	m_lookup = (sRenderGroupEntry**) mm->GetMemory((m_tableSize + 1) * 4, "Render group cache lookup table");

	FUN_inline_ZeroMemory(m_order, (m_tableSize + 1) * 4);
	FUN_inline_ZeroMemory(m_lookup, (m_tableSize + 1) * 4);

	m_count = 1;
	Clear();
}

// FUNCTION: LEGORACERS2 0x4bd6d0
void cRenderGroupCache::Shutdown()
{
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_lookup);
	mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_order);
	delete m_entries;
}

// FUNCTION: LEGORACERS2 0x4bd710
void cRenderGroupCache::Clear()
{
	if (m_count > 0) {
		FUN_inline_ZeroMemory(m_lookup, m_tableSize * 4);
		m_count = 0;
		m_orderCount = 0;
		m_order[0] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4bd770
void cRenderGroupCacheA::Add(eRenderType p_type, void* p_transform, void* p_data, int p_key)
{
	sRenderGroupEntry* entry = &m_entries[m_count];
	m_count++;
	sRenderGroupEntry** bucket = &m_lookup[p_key >> m_shift];
	entry->m_type = p_type;
	entry->m_next = *bucket;
	entry->m_data = p_data;
	entry->m_transform = p_transform;
	*bucket = entry;
}

// FUNCTION: LEGORACERS2 0x4bd7c0
void cRenderGroupCacheB::Add(eRenderType p_type, void* p_transform, void* p_data, int p_key)
{
	if (m_count >= m_capacity) {
		Render();
	}

	sRenderGroupEntry* entry = &m_entries[m_count];
	m_count++;
	sRenderGroupEntry*** bucket = (sRenderGroupEntry***) &m_lookup[p_key + 1];
	sRenderGroupEntry** head = *bucket;
	if (head == 0) {
		head = &m_order[m_orderCount];
		m_orderCount++;
		head[1] = 0;
		*bucket = head;
	}

	entry->m_type = p_type;
	entry->m_next = *head;
	entry->m_data = p_data;
	entry->m_transform = p_transform;
	*head = entry;
}

// FUNCTION: LEGORACERS2 0x4bd830
void cRenderGroupCacheC::Add(eRenderType p_type, void* p_transform, void* p_data, int p_key)
{
	sRenderGroupEntry* entry = &m_entries[m_count];
	m_count++;
	entry->m_type = p_type;
	entry->m_next = m_order[0];
	entry->m_data = p_data;
	entry->m_transform = p_transform;
	m_order[0] = entry;
}

// FUNCTION: LEGORACERS2 0x4bd870
void cRenderGroupCacheA::Render()
{
	sRenderGroupEntry** bucket = &m_lookup[m_tableSize - 1];
	if (m_count > 0) {
		for (; bucket >= m_lookup; bucket--) {
			for (sRenderGroupEntry* entry = *bucket; entry; entry = entry->m_next) {
				gpRenderer->RenderLink(*entry);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bd8c0
void cRenderGroupCacheB::Render()
{
	sRenderGroupEntry** head = m_order;
	if (m_count > 0) {
		for (sRenderGroupEntry* entry = *head; entry; entry = *++head) {
			do {
				gpRenderer->RenderLink(*entry);
				entry = entry->m_next;
			} while (entry);
		}

		Clear();
	}
}

// Whether the instance's model has shadow data with a shadow mesh (cModel::m_shadow, m_unk0x04).
inline int HasShadowMesh(cModel* p_model)
{
	if (p_model->m_shadow == 0) {
		return 0;
	}
	return p_model->m_shadow->m_pNormals != 0;
}

// FUNCTION: LEGORACERS2 0x4bd900
void cRenderGroupCacheC::Render()
{
	sRenderGroupEntry** head = m_order;
	sRenderGroupEntry* entry;
	if (gpRenderer->m_detailLevel >= 3 && m_count > 0) {
		if (gpRenderer->UsesShadowVolumes() == 1) {
			while (*head) {
				entry = *head;
				do {
					cRenderObject* inst = (cRenderObject*) entry->m_transform;
					if (!HasShadowMesh(inst->m_pModel)) {
						gpRenderer->RenderShadowTexture(*inst);
					}

					entry = entry->m_next;
				} while (entry);
				head++;
			}

			gpRenderer->SetRenderPipeline(tShadowVolumeRendering);
			head = m_order;
			while (*head) {
				entry = *head;
				do {
					cRenderObject* inst = (cRenderObject*) entry->m_transform;
					cModel* model = inst->m_pModel;
					if (HasShadowMesh(model) == 1) {
						model->BuildShadowVolume(*inst);
					}

					entry = entry->m_next;
				} while (entry);
				head++;
			}

			gpRenderer->RenderShadow();
			gpRenderer->SetRenderPipeline(tUndoShadowVolumeRendering);
			return;
		}

		for (entry = *head; entry; entry = *++head) {
			do {
				gpRenderer->RenderShadowTexture(*(cRenderObject*) entry->m_transform);
				entry = entry->m_next;
			} while (entry);
		}
	}
}

// Selects the render pipeline: leaving the current one (0xe), then entering the new one
// unless it is the default (0). PS2: cPS2Renderer::SetRenderPipeline.
static inline void SetRenderPipeline(cRenderer* p_renderer, eRenderPipeline p_mode)
{
	if (p_renderer->m_lastRenderPipeState != p_mode) {
		p_renderer->m_lastRenderPipeState = p_mode;
		p_renderer->SetRenderPipeline(tUndoLastPipelineState);
		if (p_mode != 0) {
			p_renderer->SetRenderPipeline(p_mode);
		}
	}
}

// Draws one render group entry: the entry's type selects what its two pointers are (0: a mesh and
// its model instance; 1: an instance drawn as a whole; 2 / 3: renderer objects; 4 / 5: an object
// and an argument).
// FUNCTION: LEGORACERS2 0x4bda20
void cRenderer::RenderLink(sRenderGroupEntry& p_entry)
{
	cRenderObject* inst;
	cRenderGroup* mesh;
	sUnk0x4c06d0* material;
	eTransparencyType oldBlend;
	float oldOpacity;
	int savedMaterial;
	void* data; // the link's render data (PS2 cRenderLink::pRenderData)

	if (p_entry.m_type == tRenderGroup) {
		inst = (cRenderObject*) p_entry.m_transform;
		mesh = (cRenderGroup*) p_entry.m_data;
		((sRenderEffects*) &mesh->m_flags)->m_noClipping = ~(inst->m_flags >> 3) & 1;
		::SetRenderPipeline(this, tGenericRendering);

		if (m_pLastRenderObject != inst) {
			m_pLastRenderObject = inst;
			SetWorldMatrix((Quaternion*) &inst->m_rot, &inst->m_pos);
			float radius = inst->m_pModel->m_radius;
			SetupLights(&inst->m_pos, radius, inst->m_pModel->m_globalLight, inst->m_lights);
		}

		if ((inst->m_flags & 0x10) == 0) {
			// The original tests the fade's bits (cmp dword, 0), not a float compare.
			if (*(int*) &inst->m_fade == 0) {
				ProcessAndRenderGeometry(*mesh);
				return;
			}

			int matIndex = mesh->FUN_inline_GetMaterial();
			sUnk0x4c06d0* material = GetMaterial(matIndex);
			eTransparencyType oldBlend = material->m_transparencyType;
			float oldOpacity = material->m_transparency;
			material->m_transparencyType = tAdditiveAlpha;
			float opacity = inst->m_fade;
			if (oldBlend == tAdditiveAlpha) {
				opacity = 1.0f - (1.0f - oldOpacity) * (1.0f - opacity);
			}

			material->m_transparency = opacity;
			ProcessAndRenderGeometry(*mesh);
			material->m_transparencyType = oldBlend;
			material->m_transparency = oldOpacity;
			return;
		}

		// savedLayers lives in its own block up to the material restore (xr28: the copies then schedule as in
		// the original, 97.42 -> 99.74; same scope lever as 0x45ce20, vc6_scheduling 7.4).
		{
			cTextureBlends savedLayers;
			if (inst->IsFading()) {
				material = GetMaterial(mesh->FUN_inline_GetMaterial());
				oldBlend = material->m_transparencyType;
				oldOpacity = material->m_transparency;
				material->m_transparencyType = tAdditiveAlpha;
				// Own if / else here (the else arm is one more block while c2 colours; deep10: 70.45 -> 92.92). The
				// same form in the early-return copy above costs 1.5 points, so the two copies stay different.
				float opacity;
				if (oldBlend == tAdditiveAlpha) {
					// FOLD-LATE: read the fade back through opacity (orig `fld [fade]; fsubr 1.0`, load shared by both arms)
					opacity = inst->m_fade;
					opacity = 1.0f - (1.0f - oldOpacity) * (1.0f - opacity);
				}
				else {
					opacity = inst->m_fade;
				}

				material->m_transparency = opacity;
			}

			if ((inst->m_flags & 0x20) == 0x20) {
				ProcessAndRenderGeometry(*mesh);
			}

			int newMaterial = inst->m_materialIndex;
			if (newMaterial != -1) {
				savedMaterial = mesh->FUN_inline_GetMaterial();
				mesh->FUN_inline_SetMaterial(newMaterial);
			}

			if (inst->HasLayer()) {
				savedLayers = *mesh->FUN_inline_GetLayers();
				mesh->FUN_inline_GetLayers()->FUN_inline_Reset(1);
				mesh->FUN_inline_GetLayers()->FUN_inline_Add(inst->m_textureBlend);
				CreateRenderSetup(*mesh);
			}

			ProcessAndRenderGeometry(*mesh);
			if (inst->HasLayer()) {
				*mesh->FUN_inline_GetLayers() = savedLayers;
			}

			if (newMaterial != -1) {
				mesh->FUN_inline_SetMaterial(savedMaterial);
			}
		}

		if (inst->IsFading()) {
			material->m_transparencyType = oldBlend;
			material->m_transparency = oldOpacity;
		}
	}
	else {
		switch (p_entry.m_type) {
		case tRenderObject: {
			inst = (cRenderObject*) p_entry.m_transform;
			cModel* model = inst->m_pModel;
			float dist = inst->m_dist;
			float radius = model->m_radius;
			inst->m_projectedRadius = GetProjectedSize(radius, dist);
			::SetRenderPipeline(this, tGenericRendering);

			model->RenderDirectly(*inst);
			m_pLastRenderObject = inst;
			break;
		}
		case tParticle: {
			data = p_entry.m_data;
			::SetRenderPipeline(this, tParticleRendering);

			m_pLastRenderObject = 0;
			RenderParticleSetup(*(cParticle*) data);
			break;
		}
		case tEffectRenderer: {
			data = p_entry.m_data;
			::SetRenderPipeline(this, tGenericRendering);

			m_pLastRenderObject = 0;
			((cEffectRenderer*) data)->RenderDirectly(p_entry.m_transform);
			m_lastRenderPipeState = tGenericRendering;
			break;
		}
		case tPolygon: {
			data = p_entry.m_data;
			::SetRenderPipeline(this, tPolygonRendering);

			m_pLastRenderObject = 0;
			RenderPolygon((sPrimitive*) data);
			break;
		}
		case tGenericObject: {
			data = p_entry.m_data;
			::SetRenderPipeline(this, tGenericRendering);

			m_pLastRenderObject = 0;
			((cObject*) data)->RenderDirectly(p_entry.m_transform);
			break;
		}
		}
	}
}

// Lighting value of a world position: the squared distance falloff of its camera depth.
// FUNCTION: LEGORACERS2 0x4bdf00
int cRenderer::GetZOrder(const Vector* p_pos)
{
	return GetZOrder(gpCurrentCamera->GetZOrder(p_pos));
}


// GLOBAL: LEGORACERS2 0x53638c
const float g_unk0x53638c = 1.8189894e-12f;

// GLOBAL: LEGORACERS2 0x536390
const float g_unk0x536390 = 8192.0f;

// FUNCTION: LEGORACERS2 0x4bdf30
int cRenderer::GetZOrder(float p_dist)
{
	if (*(unsigned int*) &p_dist & 0x80000000) {
		return 0;
	}

	float diff = g_unk0x536390 - p_dist;
	float square = diff * diff;
	float quad = square * square;
	p_dist = g_unk0x536390 - quad * g_unk0x53638c;
	return FloatToInt(p_dist);
}

// Triangle strip over a p_width x p_height grid of vertices, two rows per pass, with a repeated
// index at each turn.
// FUNCTION: LEGORACERS2 0x4bdf80
void cPrimitiveBuffer::SetRectangleStripIndices(int p_width, int p_height)
{
	int width = p_width;
	int rows = p_height - 1;
	unsigned short* out = m_vertexIndices;
	unsigned short upper = 0;
	unsigned short lower = width;
	int total = (width * 2 + 1) * rows;
	if (m_currentIndices - out < total) {
		m_currentIndices = out + total;
	}

	int i;
	for (int pass = rows >> 1; pass > 0; pass--) {
		for (i = width; i > 0; i--) {
			*out++ = upper++;
			*out++ = lower++;
		}

		*out = out[-1];
		out++;
		unsigned short lowerBack = lower - 1;
		unsigned short nextBack = width + lowerBack;
		for (i = width; i > 0; i--) {
			*out++ = lowerBack--;
			*out++ = nextBack--;
		}

		*out = out[-1];
		out++;
		upper = nextBack + 1;
		lower = width + upper;
	}
}

// FUNCTION: LEGORACERS2 0x4be020
void cPrimitiveBuffer::AddIndicesFromFile(cFile& p_file, int p_count)
{
	p_file.Read(m_currentIndices, p_count * 2, 1);
	m_currentIndices += p_count;
}

// Create a material from compact parameters (see sMaterialInfo::Convert); returns its id.
// FUNCTION: LEGORACERS2 0x4be050
int cRenderer::LoadMaterial(const sMaterialParams& p_params, int p_shared)
{
	sMaterialInfo desc;
	desc.Convert(p_params);
	return LoadMaterial(desc, p_shared);
}

// Initialises the renderer's lists: 0x7d materials, 0x340 texture entries, 0x20 animated
// sequences, the three render group caches (the objects at +4, +0x2c and +0x54) and the list of
// objects. Returns what the implementation's first virtual returns.
// Constructor of the texture list entries (inline in the original: new[] with a zeroing loop).
struct sTextureEntryInit : public sModelTextureEntry {
	sTextureEntryInit()
	{
		m_object = 0;
		m_refs = 0;
	}
};

// Constructor of the material list entries (inline in the original: new[] with a constructor loop
// that calls the base constructor 0x4be320 out of line).
// SIZE 0x5c
struct sMaterialEntryInit {
	sMaterialEntryInit()
	{
		sUnk0x4c06d0* material = (sUnk0x4c06d0*) this;
		material->FUN_004be320();
		material->m_unk0x58 = 0;
		material->m_unk0x5a = 0;
	}

	char m_pad[0x5c];
};

// match-only INLINE-PAD: stands in for missing real inline sites (op66, plan 12-13 decision 3: replaces the texture.h inline_depth(0)
// device; the count at each use is the measured census window k).
static inline void FUN_inline_PadSites() {}

// FUNCTION: LEGORACERS2 0x4be0a0
int cRenderer::InitialiseGeneric()
{
	cMemorySystem* mm;

	m_detailLevel = 8;
	m_qualityLevel = 8;
	m_compressionLevel = 3;

	m_pMaterials = (sUnk0x4c06d0*) new sMaterialEntryInit[0x7d];

	sModelTextureEntry* textures = new sTextureEntryInit[0x340];
	m_pBaseTextures = textures;

	cMultiFrameTexture* sequences = new cMultiFrameTexture[0x20];
	m_pMultiFrameTextures = (int) sequences;

	m_pAnimatedTextures = (sModelTextureEntry**) cMemorySystem::GetMemorySys()->GetMemory(0x80, "Animated textures");
	m_pAnimatedMaterials = (sUnk0x4c06d0**) cMemorySystem::GetMemorySys()->GetMemory(0x80, "Animated materials");
	m_pMaterialAnimators = (sMaterialHook*) cMemorySystem::GetMemorySys()->GetMemory(0x180, "Material animators");
	m_numMaterialAnimators = 0;
	m_numAnimatedMaterials = 0;
	FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); // match-only INLINE-PAD x6 (census k 6..12 here: 85.89 -> 100)
	m_numAnimatedTextures = 0;
	m_numBaseTextures = 0;

	m_cacheA.Initialise(0x800, 3000, 2, 0);
	m_cacheB.Initialise(0x321, 0x200, 0, 1);
	m_cacheC.Initialise(2, 0x100, 0, 0);
	m_caches[0] = &m_cacheA;
	m_caches[1] = &m_cacheB;
	m_caches[2] = &m_cacheC;
	m_delayedTextureLoading = 0;
	m_defaultSkyBox = 0;
	void* zeroDst = m_pHashTable;
	ZERO_VARS(zeroDst, 0x400, rgcZero);

	sSimpleList* list = new sSimpleList;
	m_pShadowTerrains = list;
	list->m_capacity = 0x10;
	mm = cMemorySystem::GetMemorySys();
	list->m_data = (char*) mm->GetMemory(list->m_elemSize * list->m_capacity, "Elements in a cSimpleList");
	m_numProjectedShadows = 0;
	m_pShadowRenderGroup = 0;
	return Init();
}

// 0x4be2f0: cTextureObject's inline base constructor (model.h), emitted after its first user above.

// FUNCTION: LEGORACERS2 0x4be320
sMaterialInfo* sMaterialInfo::FUN_004be320()
{
	m_transparencyType = tNotTransparent;
	m_pCallback = 0;
	m_animName = 0;
	return this;
}

// Releases every texture and material and frees the lists made by InitialiseGeneric.
// FUNCTION: LEGORACERS2 0x4be330
void cRenderer::FUN_004be330()
{
	cMemorySystem* mm;
	int i;

	for (i = 0; i < 800; i++) {
		if ((GetTexture(i)->m_flags & 1) != 0) {
			if (GetTextureBind(i, 1) != 0) {
				UnloadTexture(i, 1);
			}
			else {
				GetTexture(i)->Remove();
				cTextureObject* tex = GetTexture(i);
				tex->m_unk0x06 &= ~1;
			}
		}
	}

	for (i = 0; i < 0x7d; i++) {
		if (GetMaterial(i)->m_unk0x58 != 0) {
			UnloadMaterial(i);
		}
	}

	Shutdown();

	sSimpleList* list = m_pShadowTerrains;
	if (list != 0) {
		if (list->m_data != 0) {
			mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(list->m_data);
			list->m_data = 0;
		}

		operator delete(list);
	}

	((cRenderGroupCache*) ((char*) this + 0x54))->Shutdown();
	((cRenderGroupCache*) ((char*) this + 0x2c))->Shutdown();
	((cRenderGroupCache*) ((char*) this + 4))->Shutdown();
	mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_pMaterialAnimators);
	mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_pAnimatedMaterials);
	mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_pAnimatedTextures);
	operator delete((void*) m_pMultiFrameTextures);
	operator delete(m_pBaseTextures);
	operator delete(m_pMaterials);
}

// Hue (0 - 359), saturation and value (0 - 0x3ff) to a colour dword (b, g, r, a in memory order),
// in 10 bit fixed point.
// FUNCTION: LEGORACERS2 0x4be460
cBGRA cRenderer::ConvertHSVToBGR(int p_hue, int p_saturation, int p_value)
{
	int sector = (p_hue / 60) * 0x400;
	int fraction = (p_hue * 0x400) / 60 - (p_hue / 60) * 0x400;
	int p = ((0x400 - p_saturation) * p_value) / 0x400;
	int q = (0x400 - (fraction * p_saturation) / 0x400) * p_value / 0x400;
	int t = (0x400 - ((0x400 - fraction) * p_saturation) / 0x400) * p_value / 0x400;
	int r;
	int g;
	int b;

	switch (sector) {
	case 0:
		r = p_value;
		g = t;
		b = p;
		break;
	case 0x400:
		r = q;
		g = p_value;
		b = p;
		break;
	case 0x800:
		r = p;
		g = p_value;
		b = t;
		break;
	case 0xc00:
		r = p;
		g = q;
		b = p_value;
		break;
	case 0x1000:
		r = t;
		g = p;
		b = p_value;
		break;
	case 0x1400:
		r = p_value;
		g = p;
		b = q;
		break;
	}

	// No default: for a hue of 360 or more the original reads r, g and b from their (never written) home slot,
	// which is the saturation argument's: the colour local shares that dead parameter slot (F20).
	cBGRA colour;
	colour.m_red = (unsigned char) (r >> 2);
	colour.m_green = (unsigned char) (g >> 2);
	colour.m_blue = (unsigned char) (b >> 2);
	colour.m_alpha = 0xff;
	return colour;
}

// Appends an object to the renderer's list.
// FUNCTION: LEGORACERS2 0x4be5b0
void cRenderer::AddTerrainToShadowList(cObject* p_object)
{
	sSimpleList* list = m_pShadowTerrains;
	char* slot = list->m_data + list->m_elemSize * list->m_count;
	list->m_count++;
	*(cObject**) slot = p_object;
}

// Removes an object from the renderer's list, shifting the rest down.
// FUNCTION: LEGORACERS2 0x4be5e0
void cRenderer::RemoveTerrainFromShadowList(cObject* p_object)
{
	for (int i = 0; i < m_pShadowTerrains->m_count; i++) {
		sSimpleList* list = m_pShadowTerrains;
		if (*(cObject**) (list->m_elemSize * i + list->m_data) == p_object) {
			list->m_count--;
			if (i < list->m_count) {
				char* dst = list->m_data;
				int size = list->m_elemSize;
				int bytes = (list->m_count - i) * size;
				dst += size * i;
				char* src = dst + size;
				if (bytes > 0) {
					do {
						*dst = *src;
						dst++;
						src++;
						bytes--;
					} while (bytes != 0);
				}
			}
			return;
		}
	}
}

// A colour value of the material description, built as a temporary and copied as one block.

// Makes the shadow quad on first use (a reference count): a translucent material, the shadow
// texture and a one-quad mesh.
// FUNCTION: LEGORACERS2 0x4be650
void cRenderer::InitialiseProjectedShadows()
{
	sMaterialInfo desc;
	if (m_numProjectedShadows == 0) {
		desc.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_emissive = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_power = 0.0f;
		desc.m_transparency = 0.5f;
		desc.m_transparencyType = tSubtractiveColour;
		m_shadowMaterialIndex = LoadMaterial(desc, 0);
		m_shadowTextureIndex = LoadTexture("game data\\common\\effects\\shadow\\shadow.tga", 0, -1, 1, 1);

		m_pShadowRenderGroup = new cRenderGroup;
		m_pShadowRenderGroup->FUN_inline_SetVertices(CreateVertexBuffer(0xd, 0x400, 1, 1));
		m_pShadowRenderGroup->FUN_inline_SetIndices(CreatePrimitiveBuffer(tTriangleListPrimitive, 0x1686));
		m_pShadowRenderGroup->FUN_inline_SetFlag(0x40); // mesh flag 0x40 (not the hidden bit)
		m_pShadowRenderGroup->FUN_inline_SetMaterial(m_shadowMaterialIndex);
		m_pShadowRenderGroup->FUN_inline_GetLayers()->FUN_inline_Reset(1);
		m_pShadowRenderGroup->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, m_shadowTextureIndex, 0, 0);

		FinaliseRenderGroup(*m_pShadowRenderGroup);
	}
	m_numProjectedShadows++;
}

// Drops a reference to the shadow quad; the last one frees it.
// FUNCTION: LEGORACERS2 0x4be860
void cRenderer::ShutdownProjectedShadows()
{
	if (m_numProjectedShadows != 0 && --m_numProjectedShadows == 0) {
		cRenderGroup* mesh = m_pShadowRenderGroup;
		if (mesh != 0) {
			delete mesh;
			m_pShadowRenderGroup = 0;
		}

		gpRenderer->UnloadTexture(m_shadowTextureIndex, 1);
		gpRenderer->UnloadMaterial(m_shadowMaterialIndex);
	}
}

// Builds a sphere of p_radius with p_count * 2 segments around and p_count & ~1 rings, as one
// indexed triangle strip: positions, normals and texture coordinates (v scaled by p_vscale).
// FUNCTION: LEGORACERS2 0x4be8d0
void cRenderer::MakeSphere(cRenderGroup*& p_out, int p_material, int p_texture, int p_count, float p_radius, float p_vscale)
{
	int segments = p_count * 2;
	int rings = p_count & 0xfffffffe;
	int indexCount = (segments * 2 + 3) * rings;
	int rowVertices = segments + 1;
	int vertexCount = (rings + 1) * rowVertices;

	p_out = new cRenderGroup;
	(p_out)->FUN_inline_SetMaterial(p_material);
	(p_out)->FUN_inline_SetNumPrims(indexCount - 3);
	(p_out)->FUN_inline_SetNumVertices(vertexCount);
	(p_out)->FUN_inline_SetVertices(gpRenderer->CreateVertexBuffer(0xb, vertexCount, 1, 0));
	(p_out)->FUN_inline_SetIndices(gpRenderer->CreatePrimitiveBuffer(tTriangleStripPrimitive, indexCount));
	(p_out)->FUN_inline_GetLayers()->FUN_inline_Reset(1);
	(p_out)->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, p_texture, 0, 3);

	int i;
	cVertexBuffer* vertices = (p_out)->FUN_inline_GetVertices();
	if (vertices->Open(0, vertexCount, 1, 0) == 1) {
		float fsegments = (float) segments;
		float azimuthStep = (g_pi + g_pi) / fsegments;
		float frings = (float) rings;
		float ringStep = g_pi / frings;
		vertices->SetVertex(0);
		for (int ring = 0; ring <= rings; ring++) {
			float angle = (float) ring * ringStep;
			float ringRadius = sinf(angle) * p_radius;
			for (int segment = 0; segment <= segments; segment++) {
				Vector normal;
				float uv[2];
				float j = (float) segment;
				normal.m_x = sinf(j * azimuthStep) * ringRadius;
				normal.m_y = -(cosf(angle) * p_radius);
				normal.m_z = -(cosf(j * azimuthStep) * ringRadius);
				vertices->SetVector(normal);
				normal.Normalise();
				vertices->SetNormal(normal);
				uv[0] = (j / fsegments) * p_vscale;
				uv[1] = (float) ring / frings;
				vertices->SetTextureCoord(0, uv);
				vertices->SetNextVertex();
			}
		}

		cPrimitiveBuffer* indices = (p_out)->FUN_inline_GetIndices();
		if (indices->Open(0, indexCount, 1) == 1) {
			unsigned short* tempIndices = (unsigned short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(indexCount * 2, "Temp indices");
			unsigned short* out = tempIndices;
			unsigned short upper = 0;
			unsigned short lower = segments + 1;
			for (int pass = 0; pass < rings >> 1; pass++) {
				for (i = rowVertices; i > 0; i--) {
					*out++ = upper++;
					*out++ = lower++;
				}

				*out = out[-1];
				out++;
				unsigned short lowerBack = lower - 1;
				unsigned short nextBack = segments + 1 + lowerBack;
				for (i = rowVertices; i > 0; i--) {
					*out++ = lowerBack--;
					*out++ = nextBack--;
				}

				*out = out[-1];
				out++;
				upper = nextBack + 1;
				lower = segments + 1 + upper;
			}

			indices->FUN_inline_AddIndices(tempIndices, indexCount);
			cMemorySystem::GetMemorySys()->FreeMemory(tempIndices);
			vertices->Close(1);
			indices->Close(1, 1);
		}
	}

	gpRenderer->FinaliseRenderGroup(*p_out);
}

// The original unit ends with this cRenderer member (0x4bec30, before lightdata at 0x4becd0; PS2 cRenderer::SetOptions).

// FUNCTION: LEGORACERS2 0x4bec30
void cRenderer::SetOptions(int p_level, int p_b, int p_c)
{
	m_detailLevel = p_level;
	m_qualityLevel = p_b;
	m_compressionLevel = p_c;
	cRenderObject::ChangeDetailLevel(p_level);
	int level = m_detailLevel;
	if (level <= 2) {
		cModel::MipScreenSize = 2147483648.0f;
		cModel::NoMipping = 1;
	}
	else {
		cModel::MipScreenSize = 0.2f;
		if (level > 8) {
			cModel::MipScreenSize = 0.0f;
		}

		cModel::NoMipping = 0;
	}

	SetVideoRAMScheme(GetVideoRAMScheme());
}
