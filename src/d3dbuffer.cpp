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

// A table of 18 small values (0..2) that nothing reads: this unit's only initialised variable, ahead of its
// strings. Element type and grouping unknown. UNSURE-NAME UNSURE-TYPE
// GLOBAL: LEGORACERS2 0x54b000
int g_unk0x54b000[18] = { 0, 1, 1, 2, 2, 0, 0, 0, 2, 0, 0, 1, 2, 0, 1, 2, 1, 0 };

// FUNCTION: LEGORACERS2 0x4e9420
int cDisplay::ReuseVertexBuffer(int p_flags, int p_count, int p_texCount, int p_dynamic, cD3DVertexBuffer* p_vertexBuffer)
{
	int i;
	unsigned int fvf = g_display.GetFVF(p_flags, p_texCount);
	int size = g_display.GetFVFVertexSize(fvf) * p_count;
	sD3DVertexBuffer* entry;

	for (i = 0, entry = m_vertexBuffers; i < 0x80; i++, entry++) {
		if (entry->m_flags.m_used && entry->m_remaining >= size && p_dynamic == entry->m_flags.m_dynamic && fvf == entry->m_fvf) {
			p_vertexBuffer->CreateInBuffer(entry, p_flags, p_count, p_texCount, p_dynamic);
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4e94b0
cVertexBuffer* cDisplay::CreateVertexBuffer(int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	if (cApplication::GetApp()->IsEditor()) {
		p_dynamic = 1;
	}

	for (int i = 0; i < 0x1388; i++) {
		if (!m_vertexBufferObjects[i].m_entry) {
			cD3DVertexBuffer* vertexBuffer = &m_vertexBufferObjects[i];

			if (!ReuseVertexBuffer(p_flags, p_count, p_texCount, p_dynamic, vertexBuffer)) {
				vertexBuffer->Create(p_flags, p_count, p_texCount, p_dynamic);
			}

			return vertexBuffer;
		}
	}

	return 0;
}


// FUNCTION: LEGORACERS2 0x4e9540
void cD3DVertexBuffer::Delete()
{
	if (m_entry) {
		m_entry->Release();
		m_entry = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4e9560
int cD3DVertexBuffer::Create(int p_flags, int p_count, int p_texCount, int p_dynamic)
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
	m_modifiable = p_dynamic;
	m_entry = g_display.AllocateVertexBuffer(p_flags, p_count, p_texCount, p_dynamic);
	m_entry->ReserveVertices(p_count, &m_entryFirst, (void**) &m_data);
	m_uploadCount = 0;
	SetDirectAccess(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4e9640
sD3DVertexBuffer* cDisplay::AllocateVertexBuffer(int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	sD3DVertexBuffer* entry = m_vertexBuffers;

	for (int i = 0; i < 0x80; i++, entry++) {
		if ((~entry->m_flagsRaw & 1) == 1) {
			break;
		}
	}

	entry->Initialise(p_flags, p_count, p_texCount, p_dynamic);

	if (m_createImmediately == 1) {
		entry->CreateDeviceBuffer();
	}

	return entry;
}

// FUNCTION: LEGORACERS2 0x4e96a0
int cD3DVertexBuffer::CreateInBuffer(sD3DVertexBuffer* p_entry, int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	Setup(p_flags, p_count, p_texCount, 4);
	m_modifiable = p_dynamic;
	m_entry = p_entry;
	m_entry->ReserveVertices(p_count, &m_entryFirst, (void**) &m_data);
	m_uploadCount = 0;
	SetDirectAccess(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4e9770
int cD3DVertexBuffer::Open(int p_first, int p_count, int p_mode, int p_discard)
{
	if (m_flags.m_locked) {
		return 0;
	}

	if (!p_count) {
		p_count = GetNumVertices() - p_first;
	}

	m_first = p_first;
	m_count = p_count;
	m_flags.m_locked = (p_mode == 1) ? 2 : 1;

	if ((m_flagsRaw & 2) == 2) {
		m_savedData = m_data;
		m_savedStride = GetVertexSize();
		char* data = (char*) m_entry->Lock(m_entryFirst + p_first, p_count, p_mode, p_discard);
		m_data = data;
		m_stride = m_entry->m_stride;
		m_data = data - m_stride * p_first;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4e9810
void cD3DVertexBuffer::Close(int p_flag)
{
	unsigned int& flags = m_flagsRaw; // UNSURE-REF: reference local reproduces original order; author intent unverified

	if (flags & 0x30) {
		if ((flags & 2) == 2) {
			m_entry->Unlock();
			m_data = m_savedData;
			m_stride = m_savedStride;
			m_flags.m_locked = 0;
			return;
		}

		if (p_flag == 1 && m_entry->m_buffer) {
			char* data = (char*) m_entry->Lock(m_entryFirst + m_first, m_count, 1, 0);

			if (data) {
				int stride = m_entry->m_stride;

				if (GetVertexSize() == stride) {
					MemCopy(data, GetVertexOffset(m_first), GetVertexSize() * m_count);
				}
				else {
					char* source = (char*) GetVertexOffset(m_first);
					char* destination = data;
					int row = GetVertexSize();
					int destinationStride = m_entry->m_stride;

					for (int i = 0; i < m_count; i++) {
						MemCopy(destination, source, row);
						source += row;
						destination += destinationStride;
					}
				}

				m_entry->Unlock();
			}

			m_uploadCount++;
		}

		m_flags.m_locked = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4e9960
void cD3DVertexBuffer::AddVertices(cSourceVertexBuffer& p_source, int p_first)
{
	if (Open(p_first, p_source.m_numVertices, 1, 0) == 1) {
		if (p_source.m_format == GetFlags() && p_source.GetNumTextureCoords() == GetNumTextureCoords()) {
			int size = p_source.m_stride * p_source.m_numVertices;
			char* source = p_source.m_data;
			void* destination = GetVertexOffset(p_first);
			MemCopy(destination, source, size);
		}
		else {
			int texCount = p_source.m_texCount;
			int flags = GetFlags() & p_source.m_format;

			if (texCount > GetNumTextureCoords()) {
				texCount = GetNumTextureCoords();
			}

			SetVertex(p_first);
			p_source.m_cursor = p_source.m_data;

			for (int n = p_source.m_numVertices; n > 0; n--) {
				if (flags & 1) {
					SetVector(*(Vector*) (p_source.m_positionOffset + p_source.m_cursor));
				}

				if (flags & 2) {
					SetNormal(*(Vector*) (p_source.m_normalOffset + p_source.m_cursor));
				}

				if (flags & 0x14) {
					SetColour(*(cBGRA*) (p_source.m_diffuseOffset + p_source.m_cursor));
				}

				if (flags & 8) {
					for (int i = 0; i < texCount; i++) {
						SetTextureCoord(i, *(cTextureUV*) (p_source.m_cursor + i * 8 + p_source.m_texCoordOffset));
					}
				}

				SetNextVertex();
				p_source.m_cursor += p_source.m_stride;
			}
		}

		Close(1);
	}
}

// FUNCTION: LEGORACERS2 0x4e9b20
void cD3DVertexBuffer::AddVertices(cVertexBuffer& p_other, int p_first)
{
	if (Open(p_first, p_other.GetNumVertices(), 1, 0) == 1) {
		if (p_other.GetFlags() == GetFlags() && p_other.GetNumTextureCoords() == GetNumTextureCoords()) {
			int size = p_other.GetNumVertices() * p_other.GetVertexSize();
			void* source = p_other.GetVertexOffset(0);
			void* destination = GetVertexOffset(p_first);
			MemCopy(destination, source, size);
		}
		else {
			int texCount = p_other.GetNumTextureCoords();
			int flags = p_other.GetFlags() & GetFlags();

			if (texCount > GetNumTextureCoords()) {
				texCount = GetNumTextureCoords();
			}

			SetVertex(p_first);
			p_other.SetVertex(0);

			int count = p_other.GetNumVertices();
			if (count > 0) {
				int hasPosition = flags & 1;
				int hasNormal = flags & 2;
				int hasDiffuse = flags & 0x14;
				int hasTexCoords = flags & 8;

				for (int n = count; n > 0; n--) {
					if (hasPosition) {
						SetVector(*p_other.GetVector());
					}

					if (hasNormal) {
						SetNormal(*p_other.GetNormal());
					}

					if (hasDiffuse) {
						SetColour(*p_other.GetColour());
					}

					if (hasTexCoords) {
						for (int i = 0; i < texCount; i++) {
							SetTextureCoord(i, *p_other.GetTextureCoord(i));
						}
					}

					SetNextVertex();
					p_other.SetNextVertex();
				}
			}

		}
		Close(1);
	}
}

// FUNCTION: LEGORACERS2 0x4e9d00
void cD3DVertexBuffer::Copy(cSourceVertexBuffer& p_source)
{
	if (Open(0, GetNumVertices(), 0, 0) == 1) {
		char* data = p_source.m_data;
		int size = GetNumVertices() * GetVertexSize();
		MemCopy(data, GetVertexOffset(0), size);
		Close(0);
	}
}

// FUNCTION: LEGORACERS2 0x4e9d80
void cD3DVertexBuffer::SetDirectAccess(int p_a)
{
	m_flags.m_directAccessRequested = p_a & 1;
	m_flags.m_directAccess = p_a & 1;

	if (!g_display.m_resourcesLoaded) {
		m_flags.m_directAccess = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4e9db0
void cDisplay::FinaliseRenderGroup(cRenderGroup& p_group)
{
	if (p_group.m_layers.m_effects & 8) {
		CreateBumpMapDirections(p_group);
	}

	if (p_group.m_pVertexBuffer->GetFlags() & 4) {
		p_group.m_flags.m_effects.m_vertexColour = 1;
	}

	CreateRenderSetup(p_group);
}

// FUNCTION: LEGORACERS2 0x4e9df0
void cD3DVertexBuffer::SetModifiable(int p_a)
{
	if (m_modifiable != 1 || p_a) {
		m_modifiable = p_a;
	}
}

// FUNCTION: LEGORACERS2 0x4e9e10
cPrimitiveBuffer* cDisplay::CreatePrimitiveBuffer(ePrimitiveType p_type, int p_count)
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
				alloc->Allocate(0x80000);
				break;
			}
		}

		if (j == 0x40) {
			return 0;
		}
	}

	alloc->Suballocate(bytes, &allocation);

	cD3DPrimitiveBuffer* slot;
	i = 0;
	slot = m_indexBuffers;
	for (; i < 0x1388; i++, slot++) {
		if ((~slot->m_flagsRaw & 1) == 1) {
			cD3DPrimitiveBuffer* buffer = slot;
			slot->SetIndexData(p_type, p_count, (unsigned short*) allocation);
			buffer->m_buffer = 0;
			buffer->m_alloc = alloc;
			buffer->m_flags.m_directAccessRequested = 0;
			buffer->m_flags.m_directAccess = 0;
			buffer->m_flags.m_used = 1;

			if (m_createImmediately == 1) {
				buffer->CreateDeviceBuffer();
			}

			return buffer;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4e9ef0
int cD3DPrimitiveBuffer::CreateDeviceBuffer()
{
	if (m_buffer) {
		return 1;
	}

	IDirect3DDevice8* device = g_display.m_device;
	device->CreateIndexBuffer(m_maxIndices * 2, D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &m_buffer);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4e9f20
void cD3DPrimitiveBuffer::ReleaseDeviceBuffer()
{
	if (m_buffer) {
		m_buffer->Release();
		m_buffer = 0;
	}
}

// Locks the first p_count 16-bit indices of a Direct3D index buffer.
static inline int LockIndexBuffer(IDirect3DIndexBuffer8* p_buffer, int p_count, unsigned char** p_data)
{
	return p_buffer->Lock(0, p_count * 2, p_data, 0);
}

// FUNCTION: LEGORACERS2 0x4e9f40
void cD3DPrimitiveBuffer::Upload()
{
	unsigned char* data;

	if (!LockIndexBuffer(m_buffer, m_maxIndices, &data)) {
		const void* src = m_vertexIndices;
		MemCopy(data, src, m_maxIndices * 2);
		m_buffer->Unlock();
	}
}

// FUNCTION: LEGORACERS2 0x4e9fa0
void cD3DPrimitiveBuffer::SetDirectAccess(int p_direct)
{
	m_flags.m_directAccessRequested = p_direct & 1;
	m_flags.m_directAccess = p_direct & 1;

	if (!g_display.m_resourcesLoaded) {
		m_flags.m_directAccess = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4e9fd0
unsigned int cDisplay::GetFVF(unsigned int p_flags, int p_texCount)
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
int cDisplay::GetFVFVertexSize(unsigned int p_fvf)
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
int sD3DVertexBuffer::Initialise(int p_flags, int p_count, int p_texCount, int p_dynamic)
{
	m_flags.m_used = 1;
	m_refs = 0;
	m_fvf = g_display.GetFVF(p_flags, p_texCount);
	int stride = g_display.GetFVFVertexSize(m_fvf);
	m_flags.m_dynamic = p_dynamic & 1;
	m_stride = stride;

	int minimum = (gpDisplayChars->m_largeVBs == 1) ? 0x40000 : 0x10000;
	int size = stride * p_count;
	if (size <= minimum) {
		size = minimum;
	}

	m_size = size;
	m_remaining = size;
	m_used = 0;
	cApplication::GetApp()->eMemUsedWillChange();
	cMemorySystem* memManager = cMemorySystem::GetMemorySys();
	m_local = memManager->GetMemory(m_size, "Local copy of vertex buffer");
	return 1;
}

// FUNCTION: LEGORACERS2 0x4ea130
int sD3DVertexBuffer::CreateDeviceBuffer()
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
void sD3DVertexBuffer::Upload()
{
	void* data = Lock(0, m_used, 1, 0);

	if (data) {
		MemCopy(data, m_local, m_stride * m_used);
		Unlock();
	}
}

// FUNCTION: LEGORACERS2 0x4ea1e0
void sD3DVertexBuffer::ReserveVertices(int p_count, int* p_outFirst, void** p_outData)
{
	int first = m_used;
	*p_outFirst = first;
	*p_outData = (char*) m_local + first * m_stride;
	m_used += p_count;
	m_remaining -= p_count * m_stride;
	m_refs++;
}

// FUNCTION: LEGORACERS2 0x4ea220
void* sD3DVertexBuffer::Lock(int p_first, int p_count, int p_write, int p_discard)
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
void sD3DVertexBuffer::Unlock()
{
	if (m_flags.m_locked) {
		m_buffer->Unlock();
		m_flags.m_locked = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ea2f0
void sD3DVertexBuffer::Release()
{
	if (m_buffer) {
		if (--m_refs < 1) {
			ReleaseDeviceBuffer();
			cApplication::GetApp()->eMemUsedWillChange();
			cMemorySystem* memManager = cMemorySystem::GetMemorySys();
			memManager->FreeMemory(m_local);
			m_local = 0;
			m_flags.m_used = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ea340
void sD3DVertexBuffer::ReleaseDeviceBuffer()
{
	if (m_buffer) {
		m_buffer->Release();
		m_buffer = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ea360
int sD3DAlloc::Allocate(int p_size)
{
	m_count = 0;
	m_remaining = p_size;
	m_total = p_size;
	cApplication::GetApp()->eMemUsedWillChange();
	m_base = cMemorySystem::GetMemorySys()->GetMemory(p_size, "D3D buffer allocation");
	m_cursor = m_base;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4ea3b0
void sD3DAlloc::Suballocate(int p_size, void** p_out)
{
	*p_out = m_cursor;
	m_cursor = (char*) m_cursor + p_size;
	m_remaining -= p_size;
	m_count++;
}

// FUNCTION: LEGORACERS2 0x4ea3e0
void sD3DAlloc::Release()
{
	if (m_base) {
		if (--m_count < 1) {
			cApplication::GetApp()->eMemUsedWillChange();
			cMemorySystem* memManager = cMemorySystem::GetMemorySys();
			memManager->FreeMemory(m_base);
			m_base = 0;
		}
	}
}

// UNVERIFIED owner: an unreferenced 0x60004-byte object after this unit's constants; name, element type and owning
// unit are not known, only the size and position are reproduced.
// UNSURE-NAME
char g_dynamicBufferData[0x60004];
