#include "rendergroupcache.h"

#include <math.h>

#include "maths.h"
#include "asmmem.h"
#include "memmanager.h"
#include "model.h"
#include "modelinstance.h"
#include "texture.h"
#include "watercourse.h"

// The unit starts with the maths.h 2 pi initialiser (0x4bd5d0/0x4bd5e0, g_twoPi at 0x67a3cc).

// FUNCTION: LEGORACERS2 0x4bd5f0
void cRenderGroupCache::FUN_004bd5f0(int p_tableSize, int p_capacity, int p_shift, int p_unk0x10)
{
	m_capacity = p_capacity;
	m_tableSize = p_tableSize;
	m_shift = p_shift;
	m_unk0x10 = p_unk0x10;
	m_entries = new sRenderGroupEntry[p_capacity];

	cMemManager* mm = cMemManager::GetInstance();
	m_order = (sRenderGroupEntry**) mm->Alloc((m_tableSize + 1) * 4, "Render group cache order table");
	mm = cMemManager::GetInstance();
	m_lookup = (sRenderGroupEntry**) mm->Alloc((m_tableSize + 1) * 4, "Render group cache lookup table");

	FUN_inline_ZeroMemory(m_order, (m_tableSize + 1) * 4);
	FUN_inline_ZeroMemory(m_lookup, (m_tableSize + 1) * 4);

	m_count = 1;
	FUN_004bd710();
}

// FUNCTION: LEGORACERS2 0x4bd6d0
void cRenderGroupCache::FUN_004bd6d0()
{
	cMemManager* mm = cMemManager::GetInstance();
	mm->Free(m_lookup);
	mm = cMemManager::GetInstance();
	mm->Free(m_order);
	delete m_entries;
}

// FUNCTION: LEGORACERS2 0x4bd710
void cRenderGroupCache::FUN_004bd710()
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
		VTable0x04();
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
void cRenderGroupCacheA::VTable0x04()
{
	sRenderGroupEntry** bucket = &m_lookup[m_tableSize - 1];
	if (m_count > 0) {
		for (; bucket >= m_lookup; bucket--) {
			for (sRenderGroupEntry* entry = *bucket; entry; entry = entry->m_next) {
				g_renderer->FUN_004bda20(entry);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bd8c0
void cRenderGroupCacheB::VTable0x04()
{
	sRenderGroupEntry** head = m_order;
	if (m_count > 0) {
		for (sRenderGroupEntry* entry = *head; entry; entry = *++head) {
			do {
				g_renderer->FUN_004bda20(entry);
				entry = entry->m_next;
			} while (entry);
		}

		FUN_004bd710();
	}
}

// Whether the instance's model has shadow data with a shadow mesh (cModel::m_shadow, m_unk0x04).
inline int FUN_inline_HasShadow(cModel* p_model)
{
	cUnk0x38* shadow = p_model->m_shadow;
	return shadow != 0 && shadow->m_unk0x04 != 0;
}

// FUNCTION: LEGORACERS2 0x4bd900
void cRenderGroupCacheC::VTable0x04()
{
	sRenderGroupEntry** head = m_order;
	sRenderGroupEntry* entry;
	if (g_renderer->m_unk0x4d0 >= 3 && m_count > 0) {
		if (g_renderer->VTable0x190() == 1) {
			for (entry = *head; entry; entry = *++head) {
				do {
					cUnk0x48* inst = (cUnk0x48*) entry->m_unk0x0c;
					if (!FUN_inline_HasShadow(inst->m_unk0x08)) {
						g_renderer->FUN_004c6fe0(inst);
					}

					entry = entry->m_next;
				} while (entry);
			}

			g_renderer->VTable0x124(3);
			head = m_order;
			for (entry = *head; entry; entry = *++head) {
				do {
					cUnk0x48* inst = (cUnk0x48*) entry->m_unk0x0c;
					cModel* model = inst->m_unk0x08;
					if (FUN_inline_HasShadow(model) == 1) {
						model->FUN_004c6980(inst);
					}

					entry = entry->m_next;
				} while (entry);
			}

			g_renderer->VTable0x154();
			g_renderer->VTable0x124(4);
			return;
		}

		for (entry = *head; entry; entry = *++head) {
			do {
				g_renderer->FUN_004c6fe0((cUnk0x48*) entry->m_unk0x0c);
				entry = entry->m_next;
			} while (entry);
		}
	}
}

// Draws one render group entry: the entry's type selects what its two pointers are (0: a mesh and
// its model instance; 1: an instance drawn as a whole; 2 / 3: renderer objects; 4 / 5: an object
// and an argument).
// FUNCTION: LEGORACERS2 0x4bda20
void cUnk0x549dfcView::FUN_004bda20(sRenderGroupEntry* p_entry)
{
	cUnk0x48* inst;
	sModelMesh* mesh;
	sUnk0x4c06d0* material;
	int oldBlend;
	float oldOpacity;
	int savedMaterial;

	if (p_entry->m_unk0x00 == 0) {
		inst = (cUnk0x48*) p_entry->m_unk0x0c;
		mesh = (sModelMesh*) p_entry->m_unk0x08;
		mesh->m_flags.m_hidden = ~(inst->m_flags >> 3) & 1;
		if (m_unk0x4c8 != 0) {
			m_unk0x4c8 = 0;
			VTable0x124(0xe);
		}

		if (m_unk0x4cc != inst) {
			m_unk0x4cc = inst;
			VTable0x2c((sQuat*) &inst->m_rot, &inst->m_pos);
			float radius = inst->m_unk0x08->m_radius;
			VTable0x3c(&inst->m_pos, radius, inst->m_unk0x08->m_unk0x04, &inst->m_unk0xd4);
		}

		if ((inst->m_flags & 0x10) == 0) {
			// The original tests the fade's bits (cmp dword, 0), not a float compare.
			if (*(int*) &inst->m_fade == 0) {
				VTable0x4c(mesh);
				return;
			}

			material = FUN_004c06d0(mesh->m_unk0x04);
			oldBlend = material->m_unk0x48;
			oldOpacity = material->m_unk0x44;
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

		sModelMeshLayers savedLayers;
		if (*(int*) &inst->m_fade != 0) {
			material = FUN_004c06d0(mesh->m_unk0x04);
			oldBlend = material->m_unk0x48;
			oldOpacity = material->m_unk0x44;
			material->m_unk0x48 = 1;
			float opacity = inst->m_fade;
			if (oldBlend == 1) {
				opacity = 1.0f - (1.0f - oldOpacity) * (1.0f - opacity);
			}

			material->m_unk0x44 = opacity;
		}

		if ((inst->m_flags & 0x20) == 0x20) {
			VTable0x4c(mesh);
		}

		int newMaterial = inst->m_unk0xa8;
		if (newMaterial != -1) {
			savedMaterial = mesh->m_unk0x04;
			mesh->m_unk0x04 = (short) newMaterial;
		}

		if (inst->m_unk0xac.m_unk0x00 != -1) {
			savedLayers = mesh->m_layers;
			mesh->m_layers.m_mask = 0;
			mesh->m_layers.m_count = 0;
			mesh->m_layers.m_unk0x07 = 1;
			mesh->m_layers.FUN_inline_Add(inst->m_unk0xac);
			VTable0x80(mesh);
		}

		VTable0x4c(mesh);
		if (inst->m_unk0xac.m_unk0x00 != -1) {
			mesh->m_layers = savedLayers;
		}

		if (newMaterial != -1) {
			mesh->m_unk0x04 = (short) savedMaterial;
		}

		if (*(int*) &inst->m_fade != 0) {
			material->m_unk0x48 = oldBlend;
			material->m_unk0x44 = oldOpacity;
		}
	}
	else {
		switch ((int) p_entry->m_unk0x00) {
		case 1: {
			inst = (cUnk0x48*) p_entry->m_unk0x0c;
			cModel* model = inst->m_unk0x08;
			float dist = inst->m_dist;
			float radius = model->m_radius;
			inst->m_unk0xbc = VTable0x58(radius, dist);
			if (m_unk0x4c8 != 0) {
				m_unk0x4c8 = 0;
				VTable0x124(0xe);
			}

			model->FUN_004a7510(inst);
			m_unk0x4cc = inst;
			break;
		}
		case 2: {
			void* object = p_entry->m_unk0x08;
			if (m_unk0x4c8 != 5) {
				m_unk0x4c8 = 5;
				VTable0x124(0xe);
				VTable0x124(5);
			}

			m_unk0x4cc = 0;
			VTable0x14c(object);
			break;
		}
		case 3: {
			void* object = p_entry->m_unk0x08;
			if (m_unk0x4c8 != 7) {
				m_unk0x4c8 = 7;
				VTable0x124(0xe);
				VTable0x124(7);
			}

			m_unk0x4cc = 0;
			VTable0x140(object);
			break;
		}
		case 4: {
			cRenderGroupObject* object = (cRenderGroupObject*) p_entry->m_unk0x08;
			if (m_unk0x4c8 != 0) {
				m_unk0x4c8 = 0;
				VTable0x124(0xe);
			}

			m_unk0x4cc = 0;
			object->VTable0x0c(p_entry->m_unk0x0c);
			m_unk0x4c8 = 0;
			break;
		}
		case 5: {
			cRenderGroupObject* object = (cRenderGroupObject*) p_entry->m_unk0x08;
			if (m_unk0x4c8 != 0) {
				m_unk0x4c8 = 0;
				VTable0x124(0xe);
			}

			m_unk0x4cc = 0;
			object->VTable0x34(p_entry->m_unk0x0c);
			break;
		}
		}
	}
}

// Lighting value of a world position: the squared distance falloff of its camera depth.
// FUNCTION: LEGORACERS2 0x4bdf00
int cUnk0x549dfcView::FUN_004bdf00(sVec3* p_pos)
{
	return FUN_004bdf30(g_unk0x679ef0->FUN_004ba370(p_pos));
}

// The unit's pi (maths.h g_pi as emitted into this unit's .rdata). match-only: named so reccmp pairs the
// original's unannotated 0x536380 with ours.
// GLOBAL: LEGORACERS2 0x536380
static const float c_pi = 3.1415927f;

// GLOBAL: LEGORACERS2 0x53638c
const float g_unk0x53638c = 1.8189894e-12f;

// GLOBAL: LEGORACERS2 0x536390
const float g_unk0x536390 = 8192.0f;

// FUNCTION: LEGORACERS2 0x4bdf30
int cUnk0x549dfcView::FUN_004bdf30(float p_dist)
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
void cWaterIndexBuffer::FUN_004bdf80(int p_width, int p_height)
{
	short* p = m_unk0x10;
	int total = (p_width * 2 + 1) * (p_height - 1);
	if (((char*) m_unk0x14 - (char*) p) >> 1 < total) {
		m_unk0x14 = p + total;
	}

	int a = 0;
	int b = p_width;
	int i;
	for (int pass = (p_height - 1) >> 1; pass > 0; pass--) {
		for (i = p_width; i > 0; i--) {
			*p++ = (short) a++;
			*p++ = (short) b++;
		}

		*p = p[-1];
		p++;
		int c = b - 1;
		int d = p_width + c;
		for (i = p_width; i > 0; i--) {
			*p++ = (short) c--;
			*p++ = (short) d--;
		}

		*p = p[-1];
		p++;
		a = d + 1;
		b = p_width + a;
	}
}

// FUNCTION: LEGORACERS2 0x4be020
void cIndexBufferView::FUN_004be020(cFile* p_file, int p_count)
{
	p_file->FUN_004a2290(m_unk0x14, p_count * 2, 1);
	m_unk0x14 += p_count;
}

// Create a material from compact parameters (see sMaterialInfo::FUN_004c11e0); returns its id.
// FUNCTION: LEGORACERS2 0x4be050
int cUnk0x549dfcView::FUN_004be050(sMaterialParams* p_params, int p_shared)
{
	sMaterialInfo desc;
	desc.FUN_004c11e0(*p_params);
	return FUN_004c0770(&desc, p_shared);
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

// FUNCTION: LEGORACERS2 0x4be0a0
int cUnk0x549dfcView::FUN_004be0a0()
{
	cMemManager* mm;
	int i;

	m_unk0x4d0 = 8;
	m_unk0x4d4 = 8;
	m_unk0x4d8 = 3;

	sUnk0x4c06d0* materials = (sUnk0x4c06d0*) operator new(0x7d * sizeof(sUnk0x4c06d0));
	if (materials != 0) {
		sUnk0x4c06d0* material = materials;
		for (i = 0x7d; i != 0; i--) {
			material->FUN_004be320();
			material->m_unk0x58 = 0;
			material->m_unk0x5a = 0;
			material++;
		}
	}

	m_unk0x88 = materials;

	sModelTextureEntry* textures = new sTextureEntryInit[0x340];
	m_unk0x8c = textures;

	cTextureSequence* sequences = new cTextureSequence[0x20];
	m_unk0x94 = (int) sequences;

	mm = cMemManager::GetInstance();
	m_unk0x98 = (sModelTextureEntry**) mm->Alloc(0x80, "Animated textures");
	mm = cMemManager::GetInstance();
	m_unk0xa0 = (sUnk0x4c06d0**) mm->Alloc(0x80, "Animated materials");
	mm = cMemManager::GetInstance();
	m_unk0xa8 = (sMaterialHook*) mm->Alloc(0x180, "Material animators");
	m_unk0xac = 0;
	m_unk0xa4 = 0;
	m_unk0x9c = 0;
	m_unk0x90 = 0;

	cRenderGroupCache* caches = (cRenderGroupCache*) ((char*) this + 4);
	caches->FUN_004bd5f0(0x800, 3000, 2, 0);
	((cRenderGroupCache*) ((char*) this + 0x2c))->FUN_004bd5f0(0x321, 0x200, 0, 1);
	((cRenderGroupCache*) ((char*) this + 0x54))->FUN_004bd5f0(2, 0x100, 0, 0);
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
	mm = cMemManager::GetInstance();
	list->m_data = (char*) mm->Alloc(list->m_elemSize * list->m_capacity, "Elements in a cSimpleList");
	m_unk0x4c0 = 0;
	m_unk0x4b4 = 0;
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

// Releases every texture and material and frees the lists made by FUN_004be0a0.
// FUNCTION: LEGORACERS2 0x4be330
void cUnk0x549dfcView::FUN_004be330()
{
	cMemManager* mm;
	int i;

	for (i = 0; i < 800; i++) {
		if ((VTable0x114(i)->m_flags & 1) != 0) {
			if (FUN_004c0ae0(i, 1) != 0) {
				FUN_004c0ee0(i, 1);
			}
			else {
				VTable0x114(i)->VTable0x0c();
				VTable0x114(i)->m_unk0x06 &= ~1;
			}
		}
	}

	for (i = 0; i < 0x7d; i++) {
		if (FUN_004c06d0(i)->m_unk0x58 != 0) {
			FUN_004c1050(i);
		}
	}

	VTable0x04();

	sSimpleList* list = m_unk0x4c4;
	if (list != 0) {
		if (list->m_data != 0) {
			mm = cMemManager::GetInstance();
			mm->Free(list->m_data);
			list->m_data = 0;
		}

		operator delete(list);
	}

	((cRenderGroupCache*) ((char*) this + 0x54))->FUN_004bd6d0();
	((cRenderGroupCache*) ((char*) this + 0x2c))->FUN_004bd6d0();
	((cRenderGroupCache*) ((char*) this + 4))->FUN_004bd6d0();
	mm = cMemManager::GetInstance();
	mm->Free(m_unk0xa8);
	mm = cMemManager::GetInstance();
	mm->Free(m_unk0xa0);
	mm = cMemManager::GetInstance();
	mm->Free(m_unk0x98);
	operator delete((void*) m_unk0x94);
	operator delete(m_unk0x8c);
	operator delete(m_unk0x88);
}

// Appends an object to the renderer's list.
// FUNCTION: LEGORACERS2 0x4be5b0
void cUnk0x549dfcView::FUN_004be5b0(cObject* p_object)
{
	sSimpleList* list = m_unk0x4c4;
	char* slot = list->m_data + list->m_elemSize * list->m_count;
	list->m_count++;
	*(cObject**) slot = p_object;
}

// Removes an object from the renderer's list, shifting the rest down.
// FUNCTION: LEGORACERS2 0x4be5e0
void cUnk0x549dfcView::FUN_004be5e0(cObject* p_object)
{
	sSimpleList* list = m_unk0x4c4;
	int index = 0;
	if (list->m_count > 0) {
		while (*(cObject**) (list->m_elemSize * index + list->m_data) != p_object) {
			index++;
			if (list->m_count <= index) {
				return;
			}
		}

		list->m_count--;
		if (index < list->m_count) {
			int size = list->m_elemSize;
			int bytes = (list->m_count - index) * size;
			char* dst = size * index + list->m_data;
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
	}
}

// The layer header reset (mask, count, flag 7), through the layers' address as in the original.
static inline void FUN_inline_ResetLayers(sModelMeshLayers* p_layers)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = 1;
}

// Appends one layer (the fields as arguments; the mask bit is the layer id).
static inline void FUN_inline_AddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, unsigned char p_a, unsigned char p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08& layer = p_layers->m_layers[p_layers->m_count++];
		layer.m_unk0x00 = p_id;
		layer.m_unk0x04.m_unk0x00 = (short) p_texture;
		layer.m_unk0x04.m_unk0x02 = p_a;
		layer.m_unk0x04.m_unk0x03 = p_b;
		p_layers->m_mask |= 1 << p_id;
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

// The shadow quad mesh, read again through an inline accessor. match-only: the three accessor calls are
// the inline sites that leave the mesh constructor's layer array to the vector constructor iterator, as in
// the original (I11; same device as FUN_004be8d0's sSphereMeshRef).
static inline sModelMesh* FUN_inline_ShadowMesh(cUnk0x549dfcView* p_view)
{
	return p_view->m_unk0x4b4;
}

// Makes the shadow quad on first use (a reference count): a translucent material, the shadow
// texture and a one-quad mesh.
// FUNCTION: LEGORACERS2 0x4be650
void cUnk0x549dfcView::FUN_004be650()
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
		m_unk0x4b8 = FUN_004c0770(&desc, 0);
		m_unk0x4bc = FUN_004c0b70("game data\\common\\effects\\shadow\\shadow.tga", 0, -1, 1, 1);

		m_unk0x4b4 = new sModelMesh;
		m_unk0x4b4->m_unk0x0c = VTable0x44(0xd, 0x400, 1, 1);
		m_unk0x4b4->m_unk0x10 = VTable0x100(0, 0x1686);
		m_unk0x4b4->m_unk0x06 |= 0x40; // mesh flag 0x40 (not the hidden bit)
		{
			// the material id read as an int and truncated by the store (orig: dword load, word store)
			int material = m_unk0x4b8;
			m_unk0x4b4->m_unk0x04 = material;
		}
		FUN_inline_ResetLayers(&FUN_inline_ShadowMesh(this)->m_layers);
		FUN_inline_AddLayer(&FUN_inline_ShadowMesh(this)->m_layers, 0, m_unk0x4bc, 0, 0);

		VTable0x48(FUN_inline_ShadowMesh(this));
	}
	m_unk0x4c0++;
}

// Drops a reference to the shadow quad; the last one frees it.
// FUNCTION: LEGORACERS2 0x4be860
void cUnk0x549dfcView::FUN_004be860()
{
	if (m_unk0x4c0 != 0 && --m_unk0x4c0 == 0) {
		sModelMesh* mesh = m_unk0x4b4;
		if (mesh != 0) {
			delete mesh;
			m_unk0x4b4 = 0;
		}

		g_renderer->FUN_004c0ee0(m_unk0x4bc, 1);
		g_renderer->FUN_004c1050(m_unk0x4b8);
	}
}

// The caller's mesh pointer, read again through an inline accessor at every use. match-only: the accessor
// calls (with sinf / cosf and the vector's constructor) are the inline sites that leave the mesh
// constructor's layer array to the vector constructor iterator, as in the original.
struct sSphereMeshRef {
	sModelMesh* operator->() const { return m_mesh; }

	sModelMesh* m_mesh;
};

// Builds a sphere of p_radius with p_count * 2 segments around and p_count & ~1 rings, as one
// indexed triangle strip: positions, normals and texture coordinates (v scaled by p_vscale).
// FUNCTION: LEGORACERS2 0x4be8d0
void __stdcall FUN_004be8d0(sModelMesh** p_out, short p_material, short p_texture, unsigned int p_count, float p_radius, float p_vscale)
{
	int segments = p_count * 2;
	int rings = p_count & 0xfffffffe;
	int indexCount = (segments * 2 + 3) * rings;
	int rowVertices = segments + 1;
	int vertexCount = (rings + 1) * rowVertices;

	sSphereMeshRef& out = *(sSphereMeshRef*) p_out;
	sModelMesh* mesh = new sModelMesh;
	out.m_mesh = mesh;
	mesh->m_unk0x04 = p_material;
	out->m_unk0x00 = (short) indexCount - 3;
	out->m_unk0x02 = (short) vertexCount;
	(*p_out)->m_unk0x0c = g_renderer->VTable0x44(0xb, vertexCount, 1, 0);
	(*p_out)->m_unk0x10 = g_renderer->VTable0x100(1, indexCount);

	FUN_inline_ResetLayers(&out->m_layers);
	FUN_inline_AddLayer(&out->m_layers, 0, p_texture, 0, 3);

	int i;
	cVertexBufferView* vertices = out->m_unk0x0c;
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
				normal.FUN_004a4c80();
				vertices->VTable0x80(&normal);
				uv[0] = (j / fsegments) * p_vscale;
				uv[1] = (float) ring / frings;
				vertices->VTable0x90(0, uv);
				vertices->VTable0x50();
			}
		}

		cIndexBufferView* indices = out->m_unk0x10;
		if (indices->VTable0x04(0, indexCount, 1) == 1) {
			int bytes = indexCount * 2;
			short* temp = (short*) cMemManager::GetInstance()->FUN_004a40d0(bytes, "Temp indices");
			short* p = temp;
			int a = 0;
			int b = segments + 1;
			for (int pass = rings >> 1; pass > 0; pass--) {
				for (i = rowVertices; i > 0; i--) {
					*p++ = (short) a++;
					*p++ = (short) b++;
				}

				*p = p[-1];
				p++;
				b--;
				a = segments + 1 + b;
				// The way back counts down by adding 0xffff (only the low words are stored).
				for (i = rowVertices; i > 0; i--) {
					*p++ = (short) b;
					b += 0xffff;
					*p++ = (short) a;
					a += 0xffff;
				}

				*p = p[-1];
				p++;
				a++;
				b = segments + 1 + a;
			}

			FUN_inline_Memcpy(indices->m_unk0x14, temp, bytes);
			indices->m_unk0x14 = (short*) ((char*) indices->m_unk0x14 + bytes);
			cMemManager::GetInstance()->Free(temp);
			vertices->VTable0x08(1);
			indices->VTable0x08(1, 1);
		}
	}

	g_renderer->VTable0x48(*p_out);
}
