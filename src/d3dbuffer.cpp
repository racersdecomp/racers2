#include "d3dbuffer.h"

#include "app.h"
#include "display.h"

#include "maths.h"
#include "memmanager.h"
#include "memops.h"
#include "model.h"
#include "texture.h"
#include <string.h>

// The thunk at 0x4e9400 and the 2 pi initialiser at 0x4e9410 are compiler-generated.

// FUNCTION: LEGORACERS2 0x4e9420
int cDisplay::FUN_004e9420(int p_flags, int p_count, int p_texCount, int p_dynamic, cVertexBuffer* p_vertexBuffer)
{
	int i;
	unsigned int fvf = g_display.FUN_004e9fd0(p_flags, p_texCount);
	int size = g_display.FUN_004ea000(fvf) * p_count;
	sD3DVertexBuffer* entry;

	for (i = 0, entry = m_vertexBuffers; i < 0x80; i++, entry++) {
		if (entry->m_flags.m_used && entry->m_remaining >= size && p_dynamic == entry->m_flags.m_dynamic && fvf == entry->m_fvf) {
			p_vertexBuffer->FUN_004e96a0(entry, p_flags, p_count, p_texCount, p_dynamic);
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4e94b0
cVertexBuffer* cDisplay::FUN_004e94b0(int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	if (FUN_0049a760()->VTable0x14()) {
		p_dynamic = 1;
	}

	for (int i = 0; i < 0x1388; i++) {
		if (!m_vertexBufferObjects[i].m_entry) {
			cVertexBuffer* vertexBuffer = (cVertexBuffer*) &m_vertexBufferObjects[i];

			if (!FUN_004e9420(p_flags, p_count, p_texCount, p_dynamic, vertexBuffer)) {
				vertexBuffer->FUN_004e9560(p_flags, p_count, p_texCount, p_dynamic);
			}

			return vertexBuffer;
		}
	}

	return 0;
}


// FUNCTION: LEGORACERS2 0x4e9540
void cVertexBuffer::FUN_004e9540()
{
	if (m_entry) {
		m_entry->FUN_004ea2f0();
		m_entry = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4e9560
int cVertexBuffer::FUN_004e9560(int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	m_stride = 0;
	m_numVertices = p_count;
	m_texCount = p_texCount;
	m_format = p_flags;

	if (p_flags & 1) {
		m_positionOffset = 0;
		m_stride = 0xc;
	}

	m_stride = (m_stride + 3) & ~3;

	if (p_flags & 2) {
		m_normalOffset = m_stride;
		m_stride += 0xc;
	}

	m_stride = (m_stride + 3) & ~3;

	if (p_flags & 0x14) {
		m_diffuseOffset = m_stride;
		m_stride += 4;
	}

	m_stride = (m_stride + 3) & ~3;

	if (p_flags & 8) {
		if (p_texCount > 0) {
			m_texCoordOffset = m_stride;
			m_stride += p_texCount * 8;
		}
	}

	m_stride = (m_stride + 3) & ~3;
	m_unk0x04 = p_dynamic;
	m_entry = g_display.FUN_004e9640(p_flags, p_count, p_texCount, p_dynamic);
	m_entry->FUN_004ea1e0(p_count, &m_entryFirst, (void**) &m_data);
	m_unk0x3c = 0;
	FUN_004e9d80(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4e9640
sD3DVertexBuffer* cDisplay::FUN_004e9640(int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	sD3DVertexBuffer* entry = m_vertexBuffers;

	for (int i = 0; i < 0x80; i++, entry++) {
		if ((~*(unsigned int*) &entry->m_flags & 1) == 1) {
			break;
		}
	}

	entry->FUN_004ea080(p_flags, p_count, p_texCount, p_dynamic);

	if (m_unk0xc7ed4 == 1) {
		entry->FUN_004ea130();
	}

	return entry;
}

// FUNCTION: LEGORACERS2 0x4e96a0
int cVertexBuffer::FUN_004e96a0(sD3DVertexBuffer* p_entry, int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	m_stride = 0;
	m_numVertices = p_count;
	m_texCount = p_texCount;
	m_format = p_flags;

	if (p_flags & 1) {
		m_positionOffset = 0;
		m_stride = 0xc;
	}

	m_stride = (m_stride + 3) & ~3;

	if (p_flags & 2) {
		m_normalOffset = m_stride;
		m_stride += 0xc;
	}

	m_stride = (m_stride + 3) & ~3;

	if (p_flags & 0x14) {
		m_diffuseOffset = m_stride;
		m_stride += 4;
	}

	m_stride = (m_stride + 3) & ~3;

	if (p_flags & 8) {
		if (p_texCount > 0) {
			m_texCoordOffset = m_stride;
			m_stride += p_texCount * 8;
		}
	}

	m_stride = (m_stride + 3) & ~3;
	m_entry = p_entry;
	m_unk0x04 = p_dynamic;
	m_entry->FUN_004ea1e0(p_count, &m_entryFirst, (void**) &m_data);
	m_unk0x3c = 0;
	FUN_004e9d80(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4e9770
int cVertexBuffer::FUN_004e9770(int p_first, int p_count, int p_mode, int p_discard)
{
	if (m_flags.m_locked) {
		return 0;
	}

	if (!p_count) {
		p_count = VTable0x30() - p_first;
	}

	m_first = p_first;
	m_count = p_count;
	m_flags.m_locked = (p_mode == 1) ? 2 : 1;

	if ((*(unsigned int*) &m_flags & 2) == 2) {
		m_savedData = m_data;
		m_savedStride = VTable0x2c();
		char* data = (char*) m_entry->FUN_004ea220(m_entryFirst + p_first, p_count, p_mode, p_discard);
		m_data = data;
		m_stride = m_entry->m_stride;
		m_data = data - m_stride * p_first;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4e9810
void cVertexBuffer::FUN_004e9810(int p_flag)
{
	unsigned int& flags = *(unsigned int*) &m_flags;

	if (flags & 0x30) {
		if ((flags & 2) == 2) {
			m_entry->FUN_004ea2d0();
			m_data = m_savedData;
			m_stride = m_savedStride;
			m_flags.m_locked = 0;
			return;
		}

		if (p_flag == 1 && m_entry->m_buffer) {
			char* data = (char*) m_entry->FUN_004ea220(m_entryFirst + m_first, m_count, 1, 0);

			if (data) {
				int stride = m_entry->m_stride;

				if (VTable0x2c() == stride) {
					MemCopy(data, VTable0x38(m_first), VTable0x2c() * m_count);
				}
				else {
					char* source = (char*) VTable0x38(m_first);
					char* destination = data; // own variable: the orig keeps it in its own slot (F2)
					int row = VTable0x2c();
					int destinationStride = m_entry->m_stride;

					for (int i = 0; i < m_count; i++) {
						MemCopy(destination, source, row);
						source += row;
						destination += destinationStride;
					}
				}

				m_entry->FUN_004ea2d0();
			}

			m_unk0x3c++;
		}

		m_flags.m_locked = 0;
	}
}

inline int FUN_inline_TexCount(sVertexSource* p_source)
{
	return p_source->m_texCount;
}

// FUNCTION: LEGORACERS2 0x4e9960
void cVertexBuffer::FUN_004e9960(sVertexSource* p_source, int p_first)
{
	if (FUN_004e9770(p_first, p_source->m_numVertices, 1, 0) == 1) {
		if (p_source->m_format == VTable0x28() && FUN_inline_TexCount(p_source) == VTable0x34()) {
			int size = p_source->m_stride * p_source->m_numVertices;
			char* source = p_source->m_data;
			void* destination = VTable0x38(p_first);
			MemCopy(destination, source, size);
			FUN_004e9810(1);
			return;
		}

		int texCount = p_source->m_texCount;
		int flags = VTable0x28() & p_source->m_format;

		if (texCount > VTable0x34()) {
			texCount = VTable0x34();
		}

		VTable0x4c(p_first);
		p_source->m_cursor = p_source->m_data;

		for (int n = p_source->m_numVertices; n > 0; n--) {
			if (flags & 1) {
				VTable0x78(p_source->m_positionOffset + p_source->m_cursor);
			}

			if (flags & 2) {
				VTable0x80(p_source->m_normalOffset + p_source->m_cursor);
			}

			if (flags & 0x14) {
				VTable0x88(p_source->m_diffuseOffset + p_source->m_cursor);
			}

			if (flags & 8) {
				for (int i = 0; i < texCount; i++) {
					VTable0x90(i, p_source->m_cursor + i * 8 + p_source->m_texCoordOffset);
				}
			}

			VTable0x50();
			p_source->m_cursor += p_source->m_stride;
		}

		FUN_004e9810(1);
	}
}

// FUNCTION: LEGORACERS2 0x4e9b20
void cVertexBuffer::FUN_004e9b20(cVertexBuffer* p_other, int p_first)
{
	if (FUN_004e9770(p_first, p_other->VTable0x30(), 1, 0) == 1) {
		if (p_other->VTable0x28() == VTable0x28() && p_other->VTable0x34() == VTable0x34()) {
			int size = p_other->VTable0x30() * p_other->VTable0x2c();
			void* source = p_other->VTable0x38(0);
			void* destination = VTable0x38(p_first);
			MemCopy(destination, source, size);
			FUN_004e9810(1);
			return;
		}

		int texCount = p_other->VTable0x34();
		int flags = p_other->VTable0x28() & VTable0x28();

		if (texCount > VTable0x34()) {
			texCount = VTable0x34();
		}

		VTable0x4c(p_first);
		p_other->VTable0x4c(0);

		int count = p_other->VTable0x30();
		if (count > 0) {
			int hasPosition = flags & 1;
			int hasNormal = flags & 2;
			int hasDiffuse = flags & 0x14;
			int hasTexCoords = flags & 8;

			for (int n = count; n > 0; n--) {
				if (hasPosition) {
					VTable0x78(p_other->VTable0x58());
				}

				if (hasNormal) {
					VTable0x80(p_other->VTable0x60());
				}

				if (hasDiffuse) {
					VTable0x88(p_other->VTable0x68());
				}

				if (hasTexCoords) {
					for (int i = 0; i < texCount; i++) {
						VTable0x90(i, p_other->VTable0x70(i));
					}
				}

				VTable0x50();
				p_other->VTable0x50();
			}
		}

		FUN_004e9810(1);
	}
}

// FUNCTION: LEGORACERS2 0x4e9d00
void cVertexBuffer::FUN_004e9d00(sD3DSource* p_other)
{
	if (FUN_004e9770(0, VTable0x30(), 0, 0) == 1) {
		char* data = p_other->m_data;
		int size = VTable0x30() * VTable0x2c();
		MemCopy(data, VTable0x38(0), size);
		FUN_004e9810(0);
	}
}

// FUNCTION: LEGORACERS2 0x4e9d80
void cVertexBuffer::FUN_004e9d80(int p_a)
{
	m_flags.m_bit0 = p_a & 1;
	m_flags.m_bit1 = p_a & 1;

	if (!g_display.m_unk0xc7ed0) {
		m_flags.m_bit1 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4e9df0
void cVertexBuffer::FUN_004e9df0(int p_a)
{
	if (m_unk0x04 != 1 || p_a) {
		m_unk0x04 = p_a;
	}
}

// FUNCTION: LEGORACERS2 0x4e9db0
void cDisplay::FUN_004e9db0(sVertexBufferInfo* p_info)
{
	if (p_info->m_unk0x14 & 8) {
		VTable0x084((sDrawCall*) p_info); // sVertexBufferInfo is a view of sDrawCall
	}

	if (p_info->m_unk0x0c->VTable0x28() & 4) {
		p_info->m_unk0x07 |= 2;
	}

	FUN_004e24f0((sMaterialDesc*) p_info); // sVertexBufferInfo is the head of a sModelMesh / sMaterialDesc
}

// FUNCTION: LEGORACERS2 0x4e9e10
sD3DIndexBuffer* cDisplay::FUN_004e9e10(void* p_data, int p_count)
{
	int bytes = p_count * 2;
	void* allocation;
	sD3DAlloc* alloc;
	int i = 0;

	alloc = m_allocs;
	for (; i < 0x40; i++, alloc++) {
		if (alloc->m_base && alloc->m_remaining >= bytes) {
			break;
		}
	}

	if (i == 0x40) {
		int j = 0;
		alloc = m_allocs;

		for (; j < 0x40; j++, alloc++) {
			if (!alloc->m_base) {
				alloc->FUN_004ea360(0x80000);
				break;
			}
		}

		if (j == 0x40) {
			return 0;
		}
	}

	alloc->FUN_004ea3b0(bytes, &allocation);

	sD3DIndexBuffer* slot;
	i = 0;
	slot = m_indexBuffers;
	for (; i < 0x1388; i++, slot++) {
		if ((~*(unsigned int*) &slot->m_flags & 1) == 1) {
			sD3DIndexBuffer* buffer = (sD3DIndexBuffer*) slot;
			buffer->m_unk0x0c = p_data;
			buffer->m_count = p_count;
			buffer->m_unk0x14 = allocation;
			buffer->m_data = allocation;
			buffer->m_buffer = 0;
			buffer->m_alloc = alloc;
			sD3DIndexBufferFlags& flags = buffer->m_flags; // match-only: the flag word load stays below the stores (Q6)
			flags.m_bit1 = 0;
			flags.m_bit2 = 0;
			flags.m_bit0 = 1;

			if (m_unk0xc7ed4 == 1) {
				buffer->FUN_004e9ef0();
			}

			return buffer;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4e9ef0
int sD3DIndexBuffer::FUN_004e9ef0()
{
	if (m_buffer) {
		return 1;
	}

	IDirect3DDevice8* device = g_display.m_device;
	device->CreateIndexBuffer(m_count * 2, D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &m_buffer);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4e9f20
void sD3DIndexBuffer::FUN_004e9f20()
{
	if (m_buffer) {
		m_buffer->Release();
		m_buffer = 0;
	}
}

// Locks the first p_count 16-bit indices of a Direct3D index buffer.
static inline int FUN_inline_LockIndices(IDirect3DIndexBuffer8* p_buffer, int p_count, unsigned char** p_data)
{
	return p_buffer->Lock(0, p_count * 2, p_data, 0);
}

// FUNCTION: LEGORACERS2 0x4e9f40
void sD3DIndexBuffer::FUN_004e9f40()
{
	unsigned char* data;

	if (!FUN_inline_LockIndices(m_buffer, m_count, &data)) {
		const void* src = m_data;
		MemCopy(data, src, m_count * 2);
		m_buffer->Unlock();
	}
}

// FUNCTION: LEGORACERS2 0x4e9fa0
void sD3DIndexBuffer::FUN_004e9fa0(int p_a)
{
	m_flags.m_bit1 = p_a & 1;
	m_flags.m_bit2 = p_a & 1;

	if (!g_display.m_unk0xc7ed0) {
		m_flags.m_bit2 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4e9fd0
unsigned int cDisplay::FUN_004e9fd0(unsigned int p_flags, int p_texCount)
{
	unsigned int fvf = p_texCount << 8;

	if (p_flags & 1) {
		fvf |= D3DFVF_XYZ;
	}

	if (p_flags & 2) {
		fvf |= D3DFVF_NORMAL;
	}

	if (p_flags & 0x14) {
		fvf |= D3DFVF_DIFFUSE;
	}

	return fvf;
}

// FUNCTION: LEGORACERS2 0x4ea000
int cDisplay::FUN_004ea000(unsigned int p_fvf)
{
	int size = 0;

	if (p_fvf & D3DFVF_XYZ) {
		size = 0xc;
	}

	if (p_fvf & D3DFVF_NORMAL) {
		size += 0xc;
	}

	if (p_fvf & D3DFVF_DIFFUSE) {
		size += 4;
	}

	if (p_fvf & 0x100) {
		return size + 8;
	}

	if (p_fvf & 0x200) {
		return size + 0x10;
	}

	if (p_fvf & 0x300) {
		return size + 0x18;
	}

	if (p_fvf & 0x400) {
		return size + 0x20;
	}

	if (p_fvf & 0x500) {
		return size + 0x28;
	}

	if (p_fvf & 0x600) {
		return size + 0x30;
	}

	if (p_fvf & 0x700) {
		return size + 0x38;
	}

	if (p_fvf & 0x800) {
		size += 0x40;
	}

	return size;
}

// FUNCTION: LEGORACERS2 0x4ea080
int sD3DVertexBuffer::FUN_004ea080(int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	m_flags.m_used = 1;
	m_refs = 0;
	m_fvf = g_display.FUN_004e9fd0(p_flags, p_texCount);
	int stride = g_display.FUN_004ea000(m_fvf);
	m_flags.m_dynamic = p_dynamic & 1;
	m_stride = stride;

	int minimum = (g_unk0x65307c->m_largeVBs == 1) ? 0x40000 : 0x10000;
	int size = stride * p_count;
	if (size <= minimum) {
		size = minimum;
	}

	m_size = size;
	m_remaining = size;
	m_used = 0;
	FUN_0049a760()->VTable0x58();
	cMemManager* memManager = cMemManager::GetInstance();
	m_local = memManager->Alloc(m_size, "Local copy of vertex buffer");
	return 1;
}

// FUNCTION: LEGORACERS2 0x4ea130
int sD3DVertexBuffer::FUN_004ea130()
{
	unsigned int usage;

	if (m_flags.m_dynamic == 1) {
		usage = g_display.m_vbUsage | D3DUSAGE_DYNAMIC;
	}
	else {
		usage = D3DUSAGE_WRITEONLY;
	}

	if (m_buffer) {
		return 1;
	}

	return g_display.m_device->CreateVertexBuffer(m_size, usage, m_fvf, D3DPOOL_DEFAULT, &m_buffer) == 0;
}

// FUNCTION: LEGORACERS2 0x4ea180
void sD3DVertexBuffer::FUN_004ea180()
{
	void* data = FUN_004ea220(0, m_used, 1, 0);

	if (data) {
		MemCopy(data, m_local, m_stride * m_used);
		FUN_004ea2d0();
	}
}

// FUNCTION: LEGORACERS2 0x4ea1e0
void sD3DVertexBuffer::FUN_004ea1e0(int p_count, int* p_outFirst, void** p_outData)
{
	int first = m_used;
	*p_outFirst = first;
	*p_outData = (char*) m_local + first * m_stride;
	m_used += p_count;
	m_remaining -= p_count * m_stride;
	m_refs++;
}

// FUNCTION: LEGORACERS2 0x4ea220
void* sD3DVertexBuffer::FUN_004ea220(int p_first, int p_count, int p_write, int p_discard)
{
	unsigned char* data;
	unsigned int lockFlags = 0;

	if (m_flags.m_locked) {
		return 0;
	}

	m_flags.m_locked = (p_write == 1) ? 2 : 1;

	if (p_discard == 1 && p_write == 1) {
		lockFlags = D3DLOCK_DISCARD;
	}

	if (!m_buffer->Lock(m_stride * p_first, m_stride * p_count, &data, lockFlags)) {
		return data;
	}

	lockFlags &= ~D3DLOCK_DISCARD;
	return (m_buffer->Lock(m_stride * p_first, m_stride * p_count, &data, lockFlags) == 0) ? data : 0;
}

// FUNCTION: LEGORACERS2 0x4ea2d0
void sD3DVertexBuffer::FUN_004ea2d0()
{
	if (m_flags.m_locked) {
		m_buffer->Unlock();
		m_flags.m_locked = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ea2f0
void sD3DVertexBuffer::FUN_004ea2f0()
{
	if (m_buffer) {
		if (--m_refs < 1) {
			FUN_004ea340();
			FUN_0049a760()->VTable0x58();
			cMemManager* memManager = cMemManager::GetInstance();
			memManager->Free(m_local);
			m_local = 0;
			m_flags.m_used = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ea340
void sD3DVertexBuffer::FUN_004ea340()
{
	if (m_buffer) {
		m_buffer->Release();
		m_buffer = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ea360
int sD3DAlloc::FUN_004ea360(int p_size)
{
	m_count = 0;
	m_remaining = p_size;
	m_total = p_size;
	FUN_0049a760()->VTable0x58();
	m_base = cMemManager::GetInstance()->Alloc(p_size, "D3D buffer allocation");
	m_cursor = m_base;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4ea3b0
void sD3DAlloc::FUN_004ea3b0(int p_size, void** p_out)
{
	*p_out = m_cursor;
	m_cursor = (char*) m_cursor + p_size;
	m_remaining -= p_size;
	m_count++;
}

// FUNCTION: LEGORACERS2 0x4ea3e0
void sD3DAlloc::FUN_004ea3e0()
{
	if (m_base) {
		if (--m_count < 1) {
			FUN_0049a760()->VTable0x58();
			cMemManager* memManager = cMemManager::GetInstance();
			memManager->Free(m_base);
			m_base = 0;
		}
	}
}

// Release (slot 3) of the display's named textures: drops the renderer's reference to the texture id.
// FUNCTION: LEGORACERS2 0x4ea440
void cDisplayMovieTexture::VTable0x0c()
{
	g_renderer->FUN_004c0ee0(m_id, 0);
}

// Find the texture of this name among the 4 slots at 0xc7a30 (0x124 bytes each), or set up a free
// slot for it (and load it when p_load is set); 0 when all four are in use.
// FUNCTION: LEGORACERS2 0x4ea460
cTextureObject* cDisplay::VTable0x118(char* p_name, int p_load)
{
	int i;
	for (i = 0; i < 4; i++) {
		if ((m_unk0xc7a30[i].m_flags & 1) != 0 && strcmp(p_name, m_unk0xc7a30[i].m_name) == 0) {
			return &m_unk0xc7a30[i];
		}
	}

	for (i = 0; i < 4; i++) {
		if ((m_unk0xc7a30[i].m_flags & 1) == 0) {
			cTextureSequence* sequence = (cTextureSequence*) &m_unk0xc7a30[i];
			sequence->m_unk0x06 |= 3;
			sequence->FUN_004c0070(p_name);
			if (p_load != 0) {
				sequence->VTable0x04();
			}
			return sequence;
		}
	}

	return 0;
}
