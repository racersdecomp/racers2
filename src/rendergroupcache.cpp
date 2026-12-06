// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x536380
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "rendergroupcache.h"

#include <math.h>

#include "maths.h"
#include "asmmem.h"
#include "memmanager.h"
#include "model.h"
#include "modelinstance.h"
#include "texture.h"
#include "watercourse.h"
#include "bgra.h"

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
	mm->Free(m_lookup);
	mm = cMemorySystem::GetMemorySys();
	mm->Free(m_order);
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
void cRenderGroupCacheA::VTable0x00(void* p_a, void* p_b, void* p_c, int p_key)
{
	sRenderGroupEntry* entry = &m_entries[m_count];
	m_count++;
	sRenderGroupEntry** bucket = &m_lookup[p_key >> m_shift];
	entry->m_unk0x00 = p_a;
	entry->m_next = *bucket;
	entry->m_unk0x08 = p_c;
	entry->m_unk0x0c = p_b;
	*bucket = entry;
}

// FUNCTION: LEGORACERS2 0x4bd7c0
void cRenderGroupCacheB::VTable0x00(void* p_a, void* p_b, void* p_c, int p_key)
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

	entry->m_unk0x00 = p_a;
	entry->m_next = *head;
	entry->m_unk0x08 = p_c;
	entry->m_unk0x0c = p_b;
	*head = entry;
}

// FUNCTION: LEGORACERS2 0x4bd830
void cRenderGroupCacheC::VTable0x00(void* p_a, void* p_b, void* p_c, int p_key)
{
	sRenderGroupEntry* entry = &m_entries[m_count];
	m_count++;
	entry->m_unk0x00 = p_a;
	entry->m_next = m_order[0];
	entry->m_unk0x08 = p_c;
	entry->m_unk0x0c = p_b;
	m_order[0] = entry;
}

// FUNCTION: LEGORACERS2 0x4bd870
void cRenderGroupCacheA::Render()
{
	sRenderGroupEntry** bucket = &m_lookup[m_tableSize - 1];
	if (m_count > 0) {
		for (; bucket >= m_lookup; bucket--) {
			for (sRenderGroupEntry* entry = *bucket; entry; entry = entry->m_next) {
				g_renderer->RenderLink(*entry);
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
				g_renderer->RenderLink(*entry);
				entry = entry->m_next;
			} while (entry);
		}

		Clear();
	}
}

// Whether the instance's model has shadow data with a shadow mesh (cModel::m_shadow, m_unk0x04).
inline int FUN_inline_HasShadow(cModel* p_model)
{
	if (p_model->m_shadow == 0) {
		return 0;
	}
	return p_model->m_shadow->m_unk0x04 != 0;
}

// FUNCTION: LEGORACERS2 0x4bd900
void cRenderGroupCacheC::Render()
{
	sRenderGroupEntry** head = m_order;
	sRenderGroupEntry* entry;
	if (g_renderer->m_unk0x4d0 >= 3 && m_count > 0) {
		if (g_renderer->VTable0x190() == 1) {
			while (*head) {
				entry = *head;
				do {
					cRenderObject* inst = (cRenderObject*) entry->m_unk0x0c;
					if (!FUN_inline_HasShadow(inst->m_unk0x08)) {
						g_renderer->RenderShadowTexture(inst);
					}

					entry = entry->m_next;
				} while (entry);
				head++;
			}

			g_renderer->VTable0x124(3);
			head = m_order;
			while (*head) {
				entry = *head;
				do {
					cRenderObject* inst = (cRenderObject*) entry->m_unk0x0c;
					cModel* model = inst->m_unk0x08;
					if (FUN_inline_HasShadow(model) == 1) {
						model->BuildShadowVolume(inst);
					}

					entry = entry->m_next;
				} while (entry);
				head++;
			}

			g_renderer->VTable0x154();
			g_renderer->VTable0x124(4);
			return;
		}

		for (entry = *head; entry; entry = *++head) {
			do {
				g_renderer->RenderShadowTexture((cRenderObject*) entry->m_unk0x0c);
				entry = entry->m_next;
			} while (entry);
		}
	}
}

// Selects the render pipeline: leaving the current one (0xe), then entering the new one
// unless it is the default (0). PS2: cPS2Renderer::SetRenderPipeline.
static inline void SetRenderPipeline(cRenderer* p_renderer, int p_mode)
{
	if (p_renderer->m_unk0x4c8 != p_mode) {
		p_renderer->m_unk0x4c8 = p_mode;
		p_renderer->VTable0x124(0xe);
		if (p_mode != 0) {
			p_renderer->VTable0x124(p_mode);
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
	int oldBlend;
	float oldOpacity;
	int savedMaterial;
	cRenderGroupObject* object;

	if (p_entry.m_unk0x00 == 0) {
		inst = (cRenderObject*) p_entry.m_unk0x0c;
		mesh = (cRenderGroup*) p_entry.m_unk0x08;
		((sModelMeshFlagBits*) &mesh->m_flags)->m_hidden = ~(inst->m_flags >> 3) & 1;
		SetRenderPipeline(this, 0);

		if (m_unk0x4cc != inst) {
			m_unk0x4cc = inst;
			VTable0x2c((Quaternion*) &inst->m_rot, &inst->m_pos);
			float radius = inst->m_unk0x08->m_radius;
			VTable0x3c(&inst->m_pos, radius, inst->m_unk0x08->m_unk0x04, &inst->m_unk0xd4);
		}

		if ((inst->m_flags & 0x10) == 0) {
			// The original tests the fade's bits (cmp dword, 0), not a float compare.
			if (*(int*) &inst->m_fade == 0) {
				VTable0x4c(mesh);
				return;
			}

			int matIndex = mesh->FUN_inline_GetMaterial();
			sUnk0x4c06d0* material = GetMaterial(matIndex);
			int oldBlend = material->m_unk0x48;
			float oldOpacity = material->m_unk0x44;
			material->m_unk0x48 = 1;
			float opacity = inst->m_fade;
			if (oldBlend == 1) {
				opacity = 1.0f - (1.0f - oldOpacity) * (1.0f - opacity);
			}

			material->m_unk0x44 = opacity;
			VTable0x4c(mesh);
			material->m_unk0x48 = oldBlend;
			material->m_unk0x44 = oldOpacity;
			return;
		}

		// savedLayers lives in its own block up to the material restore (xr28: the copies then schedule as in
		// the original, 97.42 -> 99.74; same scope lever as 0x45ce20, vc6_scheduling 7.4).
		{
			sModelMeshLayers savedLayers;
			if (inst->IsFading()) {
				material = GetMaterial(mesh->FUN_inline_GetMaterial());
				oldBlend = material->m_unk0x48;
				oldOpacity = material->m_unk0x44;
				material->m_unk0x48 = 1;
				// Own if / else here (the else arm is one more block while c2 colours; deep10: 70.45 -> 92.92). The
				// same form in the early-return copy above costs 1.5 points, so the two copies stay different.
				float opacity;
				if (oldBlend == 1) {
					// FOLD-LATE: read the fade back through opacity (orig `fld [fade]; fsubr 1.0`, load shared by both arms)
					opacity = inst->m_fade;
					opacity = 1.0f - (1.0f - oldOpacity) * (1.0f - opacity);
				}
				else {
					opacity = inst->m_fade;
				}

				material->m_unk0x44 = opacity;
			}

			if ((inst->m_flags & 0x20) == 0x20) {
				VTable0x4c(mesh);
			}

			int newMaterial = inst->m_unk0xa8;
			if (newMaterial != -1) {
				savedMaterial = mesh->FUN_inline_GetMaterial();
				mesh->FUN_inline_SetMaterial(newMaterial);
			}

			if (inst->HasLayer()) {
				savedLayers = mesh->m_layers;
				mesh->m_layers.FUN_inline_Reset(1);
				mesh->m_layers.FUN_inline_Add(inst->m_unk0xac);
				VTable0x80(mesh);
			}

			VTable0x4c(mesh);
			if (inst->HasLayer()) {
				mesh->m_layers = savedLayers;
			}

			if (newMaterial != -1) {
				mesh->FUN_inline_SetMaterial(savedMaterial);
			}
		}

		if (inst->IsFading()) {
			material->m_unk0x48 = oldBlend;
			material->m_unk0x44 = oldOpacity;
		}
	}
	else {
		switch ((int) p_entry.m_unk0x00) {
		case 1: {
			inst = (cRenderObject*) p_entry.m_unk0x0c;
			cModel* model = inst->m_unk0x08;
			float dist = inst->m_dist;
			float radius = model->m_radius;
			inst->m_unk0xbc = VTable0x58(radius, dist);
			SetRenderPipeline(this, 0);

			model->RenderDirectly(inst);
			m_unk0x4cc = inst;
			break;
		}
		case 2: {
			object = (cRenderGroupObject*) p_entry.m_unk0x08;
			SetRenderPipeline(this, 5);

			m_unk0x4cc = 0;
			VTable0x14c(object);
			break;
		}
		case 4: {
			object = (cRenderGroupObject*) p_entry.m_unk0x08;
			SetRenderPipeline(this, 0);

			m_unk0x4cc = 0;
			object->VTable0x0c(p_entry.m_unk0x0c);
			m_unk0x4c8 = 0;
			break;
		}
		case 3: {
			object = (cRenderGroupObject*) p_entry.m_unk0x08;
			SetRenderPipeline(this, 7);

			m_unk0x4cc = 0;
			VTable0x140(object);
			break;
		}
		case 5: {
			object = (cRenderGroupObject*) p_entry.m_unk0x08;
			SetRenderPipeline(this, 0);

			m_unk0x4cc = 0;
			object->VTable0x34(p_entry.m_unk0x0c);
			break;
		}
		}
	}
}

// Lighting value of a world position: the squared distance falloff of its camera depth.
// FUNCTION: LEGORACERS2 0x4bdf00
int cRenderer::FUN_004bdf00(Vector* p_pos)
{
	return FUN_004bdf30(gpCurrentCamera->GetZOrder(p_pos));
}


// GLOBAL: LEGORACERS2 0x53638c
const float g_unk0x53638c = 1.8189894e-12f;

// GLOBAL: LEGORACERS2 0x536390
const float g_unk0x536390 = 8192.0f;

// FUNCTION: LEGORACERS2 0x4bdf30
int cRenderer::FUN_004bdf30(float p_dist)
{
	if (*(unsigned int*) &p_dist & 0x80000000) {
		return 0;
	}

	float diff = g_unk0x536390 - p_dist;
	float square = diff * diff;
	float quad = square * square;
	p_dist = g_unk0x536390 - quad * g_unk0x53638c;
	return FUN_inline_FloatToInt(p_dist);
}

// Triangle strip over a p_width x p_height grid of vertices, two rows per pass, with a repeated
// index at each turn.
// FUNCTION: LEGORACERS2 0x4bdf80
void cWaterIndexBuffer::SetRectangleStripIndices(int p_width, int p_height)
{
	int width = p_width;
	int rows = p_height - 1;
	short* out = m_unk0x10;
	unsigned short upper = 0;
	unsigned short lower = width;
	int total = (width * 2 + 1) * rows;
	if (((char*) m_unk0x14 - (char*) out) >> 1 < total) {
		m_unk0x14 = out + total;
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
void cIndexBufferView::AddIndicesFromFile(cFile* p_file, int p_count)
{
	p_file->FUN_004a2290(m_unk0x14, p_count * 2, 1);
	m_unk0x14 += p_count;
}

// Create a material from compact parameters (see sMaterialInfo::Convert); returns its id.
// FUNCTION: LEGORACERS2 0x4be050
int cRenderer::FUN_004be050(sMaterialParams* p_params, int p_shared)
{
	sMaterialInfo desc;
	desc.Convert(*p_params);
	return LoadMaterial(&desc, p_shared);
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

// FUNCTION: LEGORACERS2 0x4be0a0
int cRenderer::InitialiseGeneric()
{
	cMemorySystem* mm;

	m_unk0x4d0 = 8;
	m_unk0x4d4 = 8;
	m_unk0x4d8 = 3;

	m_unk0x88 = (sUnk0x4c06d0*) new sMaterialEntryInit[0x7d];

	sModelTextureEntry* textures = new sTextureEntryInit[0x340];
	m_unk0x8c = textures;

	cMultiFrameTexture* sequences = new cMultiFrameTexture[0x20];
	m_unk0x94 = (int) sequences;

	m_unk0x98 = (sModelTextureEntry**) cMemorySystem::GetMemorySys()->GetMemory(0x80, "Animated textures");
	m_unk0xa0 = (sUnk0x4c06d0**) cMemorySystem::GetMemorySys()->GetMemory(0x80, "Animated materials");
	m_unk0xa8 = (sMaterialHook*) cMemorySystem::GetMemorySys()->GetMemory(0x180, "Material animators");
	m_unk0xac = 0;
	m_unk0xa4 = 0;
	m_unk0x9c = 0;
	m_unk0x90 = 0;

	cRenderGroupCache* caches = (cRenderGroupCache*) ((char*) this + 4);
	caches->Initialise(0x800, 3000, 2, 0);
	((cRenderGroupCache*) ((char*) this + 0x2c))->Initialise(0x321, 0x200, 0, 1);
	((cRenderGroupCache*) ((char*) this + 0x54))->Initialise(2, 0x100, 0, 0);
	m_unk0x7c = (cUnk0x549dfcSub*) ((char*) this + 4);
	m_unk0x80 = (cUnk0x549dfcSub*) ((char*) this + 0x2c);
	m_unk0x84 = (cUnk0x549dfcSub*) ((char*) this + 0x54);
	m_unk0xb0 = 0;
	m_unk0x4dc = 0;
	void* zeroDst = m_unk0xb4;
	ZERO_VARS(zeroDst, 0x400, rgcZero);

	sSimpleList* list = new sSimpleList;
	m_unk0x4c4 = list;
	list->m_capacity = 0x10;
	mm = cMemorySystem::GetMemorySys();
	list->m_data = (char*) mm->GetMemory(list->m_elemSize * list->m_capacity, "Elements in a cSimpleList");
	m_unk0x4c0 = 0;
	ShadowMaterialIndex = 0;
	return VTable0x00();
}

// 0x4be2f0: cTextureObject's inline base constructor (model.h), emitted after its first user above.

// FUNCTION: LEGORACERS2 0x4be320
sMaterialInfo* sMaterialInfo::FUN_004be320()
{
	m_unk0x48 = 0;
	m_unk0x54 = 0;
	m_unk0x4c = 0;
	return this;
}

// Releases every texture and material and frees the lists made by InitialiseGeneric.
// FUNCTION: LEGORACERS2 0x4be330
void cRenderer::FUN_004be330()
{
	cMemorySystem* mm;
	int i;

	for (i = 0; i < 800; i++) {
		if ((VTable0x114(i)->m_flags & 1) != 0) {
			if (GetTextureBind(i, 1) != 0) {
				UnloadTexture(i, 1);
			}
			else {
				VTable0x114(i)->VTable0x0c();
				cTextureObject* tex = VTable0x114(i);
				tex->m_unk0x06 &= ~1;
			}
		}
	}

	for (i = 0; i < 0x7d; i++) {
		if (GetMaterial(i)->m_unk0x58 != 0) {
			UnloadMaterial(i);
		}
	}

	VTable0x04();

	sSimpleList* list = m_unk0x4c4;
	if (list != 0) {
		if (list->m_data != 0) {
			mm = cMemorySystem::GetMemorySys();
			mm->Free(list->m_data);
			list->m_data = 0;
		}

		operator delete(list);
	}

	((cRenderGroupCache*) ((char*) this + 0x54))->Shutdown();
	((cRenderGroupCache*) ((char*) this + 0x2c))->Shutdown();
	((cRenderGroupCache*) ((char*) this + 4))->Shutdown();
	mm = cMemorySystem::GetMemorySys();
	mm->Free(m_unk0xa8);
	mm = cMemorySystem::GetMemorySys();
	mm->Free(m_unk0xa0);
	mm = cMemorySystem::GetMemorySys();
	mm->Free(m_unk0x98);
	operator delete((void*) m_unk0x94);
	operator delete(m_unk0x8c);
	operator delete(m_unk0x88);
}

// Hue (0 - 359), saturation and value (0 - 0x3ff) to a colour dword (b, g, r, a in memory order),
// in 10 bit fixed point.
// FUNCTION: LEGORACERS2 0x4be460
cBGRA cRenderer::FUN_004be460(int p_hue, int p_saturation, int p_value)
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
	sSimpleList* list = m_unk0x4c4;
	char* slot = list->m_data + list->m_elemSize * list->m_count;
	list->m_count++;
	*(cObject**) slot = p_object;
}

// Removes an object from the renderer's list, shifting the rest down.
// FUNCTION: LEGORACERS2 0x4be5e0
void cRenderer::RemoveTerrainFromShadowList(cObject* p_object)
{
	int i = 0;
	sSimpleList* list = m_unk0x4c4;
	int count = list->m_count;
	for (; i < count; i++) {
		// match-only: a redundant bound test ahead of the element loads (LOOPOPT-GATE). It keeps the loads
		// out of a block that dominates every loop exit, so c2's LICM leaves them in the loop like the original;
		// the test itself is threaded away after loop optimisation (its first-iteration copy stays).
		if (i >= count) {
			return;
		}
		if (*(cObject**) (list->m_elemSize * i + list->m_data) == p_object) {
			int& mc = list->m_count;
			mc--;
			if (i < mc) {
				char* dst = list->m_data;
				int size = list->m_elemSize;
				int bytes = (mc - i) * size;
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
struct sShadowColour : public sMaterialColourValue {
	sShadowColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// Makes the shadow quad on first use (a reference count): a translucent material, the shadow
// texture and a one-quad mesh.
// FUNCTION: LEGORACERS2 0x4be650
void cRenderer::InitialiseProjectedShadows()
{
	sMaterialInfo desc;
	if (m_unk0x4c0 == 0) {
		desc.m_diffuse = sShadowColour(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_ambient = sShadowColour(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_specular = sShadowColour(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_emissive = sShadowColour(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_power = 0.0f;
		desc.m_unk0x44 = 0.5f;
		desc.m_unk0x48 = 6;
		m_unk0x4b8 = LoadMaterial(&desc, 0);
		m_unk0x4bc = LoadTexture("game data\\common\\effects\\shadow\\shadow.tga", 0, -1, 1, 1);

		ShadowMaterialIndex = new cRenderGroup;
		ShadowMaterialIndex->FUN_inline_SetVertices(VTable0x44(0xd, 0x400, 1, 1));
		ShadowMaterialIndex->FUN_inline_SetIndices(VTable0x100(0, 0x1686));
		ShadowMaterialIndex->FUN_inline_SetFlag(0x40); // mesh flag 0x40 (not the hidden bit)
		ShadowMaterialIndex->FUN_inline_SetMaterial(m_unk0x4b8);
		ShadowMaterialIndex->m_layers.FUN_inline_Reset(1);
		ShadowMaterialIndex->m_layers.FUN_inline_AddLayer(0, m_unk0x4bc, 0, 0);

		VTable0x48(ShadowMaterialIndex);
	}
	m_unk0x4c0++;
}

// Drops a reference to the shadow quad; the last one frees it.
// FUNCTION: LEGORACERS2 0x4be860
void cRenderer::ShutdownProjectedShadows()
{
	if (m_unk0x4c0 != 0 && --m_unk0x4c0 == 0) {
		cRenderGroup* mesh = ShadowMaterialIndex;
		if (mesh != 0) {
			delete mesh;
			ShadowMaterialIndex = 0;
		}

		g_renderer->UnloadTexture(m_unk0x4bc, 1);
		g_renderer->UnloadMaterial(m_unk0x4b8);
	}
}

// Builds a sphere of p_radius with p_count * 2 segments around and p_count & ~1 rings, as one
// indexed triangle strip: positions, normals and texture coordinates (v scaled by p_vscale).
// FUNCTION: LEGORACERS2 0x4be8d0
void cRenderer::MakeSphere(cRenderGroup** p_out, int p_material, int p_texture, unsigned int p_count, float p_radius, float p_vscale)
{
	int segments = p_count * 2;
	int rings = p_count & 0xfffffffe;
	int indexCount = (segments * 2 + 3) * rings;
	int rowVertices = segments + 1;
	int vertexCount = (rings + 1) * rowVertices;

	*p_out = new cRenderGroup;
	(*p_out)->FUN_inline_SetMaterial(p_material);
	(*p_out)->FUN_inline_SetNumPrims(indexCount - 3);
	(*p_out)->FUN_inline_SetNumVertices(vertexCount);
	(*p_out)->FUN_inline_SetVertices(g_renderer->VTable0x44(0xb, vertexCount, 1, 0));
	(*p_out)->FUN_inline_SetIndices(g_renderer->VTable0x100(1, indexCount));
	(*p_out)->m_layers.FUN_inline_Reset(1);
	(*p_out)->m_layers.FUN_inline_AddLayer(0, p_texture, 0, 3);

	int i;
	cVertexBufferView* vertices = (*p_out)->FUN_inline_GetVertices();
	if (vertices->VTable0x04(0, vertexCount, 1, 0) == 1) {
		float fsegments = (float) segments;
		float azimuthStep = (c_pi + c_pi) / fsegments;
		float frings = (float) rings;
		float ringStep = c_pi / frings;
		vertices->VTable0x4c(0);
		for (int ring = 0; ring <= rings; ring++) {
			float angle = (float) ring * ringStep;
			float ringRadius = sinf(angle) * p_radius;
			for (int segment = 0; segment <= segments; segment++) {
				sVec3C normal;
				float uv[2];
				float j = (float) segment;
				normal.m_x = sinf(j * azimuthStep) * ringRadius;
				normal.m_y = -(cosf(angle) * p_radius);
				normal.m_z = -(cosf(j * azimuthStep) * ringRadius);
				vertices->VTable0x78(&normal);
				normal.Normalise();
				vertices->VTable0x80(&normal);
				uv[0] = (j / fsegments) * p_vscale;
				uv[1] = (float) ring / frings;
				vertices->VTable0x90(0, uv);
				vertices->VTable0x50();
			}
		}

		cIndexBufferView* indices = (*p_out)->FUN_inline_GetIndices();
		if (indices->VTable0x04(0, indexCount, 1) == 1) {
			short* tempIndices = (short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(indexCount * 2, "Temp indices");
			short* out = tempIndices;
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
			cMemorySystem::GetMemorySys()->Free(tempIndices);
			vertices->VTable0x08(1);
			indices->VTable0x08(1, 1);
		}
	}

	g_renderer->VTable0x48(*p_out);
}

// The original unit ends with this cDisplay member (0x4bec30, before lightdata at 0x4becd0).
extern float g_unk0x549bd8;
extern int g_unk0x58a170;

// FUNCTION: LEGORACERS2 0x4bec30
void cDisplay::SetOptions(int p_level, int p_b, int p_c)
{
	m_unk0x4d0 = p_level;
	m_unk0x4d4 = p_b;
	m_unk0x4d8 = p_c;
	cRenderObject::FUN_004aa300(p_level);
	int level = m_unk0x4d0;
	if (level <= 2) {
		g_unk0x549bd8 = 2147483648.0f;
		g_unk0x58a170 = 1;
	}
	else {
		g_unk0x549bd8 = 0.2f;
		if (level > 8) {
			g_unk0x549bd8 = 0.0f;
		}

		g_unk0x58a170 = 0;
	}

	VTable0x188(GetUnk0x7ec());
}
