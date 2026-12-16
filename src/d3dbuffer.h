#ifndef D3DBUFFER_H
#define D3DBUFFER_H

#include <d3d8.h>
#include "vertexbuffer.h"
#include "primitivebuffer.h"
#include "memmanager.h"
#include "maths.h" // Vector (the per-vertex writers; op63)
#include "vec2.h"

struct sSurfaceInfo; // display.h


// Direct3D 8 vertex and index buffer management (0x4e9400 - 0x4ea420). The class names are guesses.

// A block of memory that D3D buffer data is carved out of, 0x14 bytes.
struct sD3DAlloc {
	sD3DAlloc() : m_base(0) {}

	int FUN_004ea360(int p_size);
	void FUN_004ea3b0(int p_size, void** p_out);
	void FUN_004ea3e0();

	int m_total;     // 0x00
	int m_remaining; // 0x04
	int m_count;     // 0x08
	void* m_base;    // 0x0c
	void* m_cursor;  // 0x10
};

// Flag bits of a vertex buffer (at 0x04).
struct sD3DVertexBufferFlags {
	unsigned int m_used : 1;
	unsigned int m_dynamic : 1;
	unsigned int m_locked : 2; // 1 read, 2 write
};

// One Direct3D vertex buffer together with the local copy kept in system memory, 0x24 bytes.
struct sD3DVertexBuffer {
	sD3DVertexBuffer() : m_buffer(0), m_local(0) { m_flagsRaw &= 0xfffffff2; }
	~sD3DVertexBuffer(); // inline in display.cpp (only g_display's arrays are destroyed)

	int FUN_004ea080(int p_flags, int p_count, int p_texCount, int p_dynamic);
	int FUN_004ea130();
	void FUN_004ea180();
	void FUN_004ea1e0(int p_count, int* p_outFirst, void** p_outData);
	void* FUN_004ea220(int p_first, int p_count, int p_write, int p_discard);
	void FUN_004ea2d0();
	void FUN_004ea2f0();
	void FUN_004ea340();

	IDirect3DVertexBuffer8* m_buffer; // 0x00
	union {
		sD3DVertexBufferFlags m_flags; // 0x04
		unsigned int m_flagsRaw;
	};
	unsigned int m_fvf;               // 0x08
	int m_used;                       // 0x0c: vertices handed out
	int m_size;                       // 0x10: bytes
	int m_remaining;                  // 0x14: bytes still free
	int m_stride;                     // 0x18
	void* m_local;                    // 0x1c: local copy
	int m_refs;                       // 0x20
};

// Flag bits of an index buffer (at 0x2c).
struct sD3DIndexBufferFlags {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
	unsigned int m_bit3 : 1;
	unsigned int m_bit4 : 1;
};

// One Direct3D index buffer, 0x30 bytes: the PC platform index buffer (name ours, UNVERIFIED; PS2 analogue
// cPS2PrimitiveBuffer). Evidence for the base: its inlined destructor in g_display's teardown (0x4ab470) stores 0x535538,
// runs its own release, then stores 0x53551c and runs cPrimitiveBuffer's release (0x4ab560's body).
// VTABLE: LEGORACERS2 0x535538
class cD3DPrimitiveBuffer : public cPrimitiveBuffer {
public:
	cD3DPrimitiveBuffer(); // 0x4abe30, called from the display's constructor
	~cD3DPrimitiveBuffer(); // inline in display.cpp

	virtual void Delete();                                   // 0x4ab860: release the D3D buffer and the allocation
	virtual int Open(int p_first, int p_count, int p_mode);  // 0x4ab890: lock
	virtual void Close(int p_written, int p_unused);         // 0x4ab900: unlock (1: written)
	virtual void SetModifiable(int p_modifiable);            // 0x4ab9c0: sets bit 4
	virtual void SetDirectAccess(int p_direct);              // 0x4e9fa0
	virtual void Optimise() = 0; // pure in the original (_purecall in the vtable)
	virtual void* GetHardwareBuffer() { return m_buffer; } // 0x4ab850 (shared with cD3DVertexBuffer::GetVertexSize)

	int FUN_004e9ef0();
	void FUN_004e9f20();
	void FUN_004e9f40();

	IDirect3DIndexBuffer8* m_buffer;   // 0x18
	unsigned short* m_saved;           // 0x1c m_vertexIndices while the buffer is locked
	sD3DAlloc* m_alloc;                // 0x20
	int m_lockStart;                   // 0x24
	int m_lockCount;                   // 0x28
	union {
		sD3DIndexBufferFlags m_flags;  // 0x2c
		unsigned int m_flagsRaw;
	};
};


// Flag bits of a vertex buffer object (at 0x4c).
struct sVertexBufferObjectFlags {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1; // backed by a Direct3D buffer
	unsigned int m_unk : 2;
	unsigned int m_locked : 2;
};

// Vertex data in memory, PS2 cSourceVertexBuffer (Setup in Splines.cpp; the PC string "cSourceVertexBuffer" tags
// its allocations), read by cD3DVertexBuffer::AddVertices / Copy. Built on the stack by the spline / AI-track
// cross sections and new'd (two of them) by the occlusion determiner.
class cSourceVertexBuffer {
public:
	cSourceVertexBuffer() {}
	// Lays out the vertex and allocates owned data for p_count vertices (op63: every PC site that built one with a
	// layout allocated right after it - aitrack.cpp, spline.cpp, occlusion.cpp's new-expression arm).
	cSourceVertexBuffer(unsigned short p_flags, short p_count, int p_texCount, int p_align)
	{
		Setup(p_flags, p_count, p_texCount, p_align);
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		m_data = (char*) mm->GetMemory(m_numVertices * m_stride, "cSourceVertexBuffer");
		m_owned = 1;
	}
	// PS2 cSourceVertexBuffer::~cSourceVertexBuffer() (multidef in AI System / Models / Splines / Terrain Oclusion):
	// frees owned data (was sVertexBufferData's destructor and file-local copies, op63).
	~cSourceVertexBuffer()
	{
		if (m_owned && m_data) {
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(m_data);
		}
	}

	// FUNCTION: LEGORACERS2 0x4b5f10
	void Setup(unsigned int p_flags, int p_count, int p_texCount, int p_align) // lay out the vertex (aitrack.cpp)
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

	char* GetTextureCoords() { return m_cursor + m_texCoordOffset; }
	char* GetTextureCoords(int p_index) { return m_data + m_stride * p_index + m_texCoordOffset; }
	// Per-vertex writers (op63). No PS2 symbol (inlined at every site); names and signatures from the sibling
	// cPS2VertexBuffer interface (SetVector / SetNormal / SetTextureCoord(int, ...)). UNSURE-NAME.
	Vector* GetVector() { return (Vector*) (m_cursor + m_positionOffset); }
	Vector* GetVector(int p_index) { return (Vector*) (m_data + m_stride * p_index + m_positionOffset); }
	void SetNextVertex() { m_cursor += m_stride; }
	int GetNumTextureCoords() const { return m_texCount; } // op64 (d3dbuffer.cpp)
	void SetVector(int p_index, const Vector& p_v) { *(Vector*) (m_data + m_stride * p_index + m_positionOffset) = p_v; }
	void SetNormal(int p_index, const Vector& p_v) { *(Vector*) (m_data + m_stride * p_index + m_normalOffset) = p_v; }
	void SetTextureCoord(int p_index, const sVec2& p_uv) { *(sVec2*) (m_data + m_stride * p_index + m_texCoordOffset) = p_uv; }

	int m_positionOffset;       // 0x00
	int m_normalOffset;         // 0x04
	int m_diffuseOffset;        // 0x08
	int m_texCoordOffset;       // 0x0c
	int m_stride;               // 0x10
	int m_texCount;             // 0x14
	unsigned short m_format;    // 0x18 flags passed to the layout
	unsigned short m_numVertices; // 0x1a
	unsigned short m_owned;     // 0x1c m_data was allocated by the buffer
	unsigned short m_unk0x1e;   // 0x1e
	char* m_data;               // 0x20
	char* m_cursor;             // 0x24
};

// The vertex data of a vertex buffer object: cSourceVertexBuffer as cD3DVertexBuffer's base at +0x08. Evidence:
// the inlined cD3DVertexBuffer destructor in 0x4ab470 converts `this ? this + 8 : 0` and then frees m_data
// when owned (this base's destructor, written there by hand: see display.cpp); the constructor 0x4abde0
// stores the layout of format 0xb (position, normal, one texture set, stride 0x20) before the vtable.
struct sVertexBufferData : public cSourceVertexBuffer {
	sVertexBufferData()
	{
		m_owned = 0;
		m_numVertices = 0;
		m_texCount = 1;
		m_format = 0xb;
		m_positionOffset = 0;
		m_normalOffset = 0xc;
		m_texCoordOffset = 0x18;
		m_stride = 0x20;
		m_data = 0;
	}
};

// The PC vertex buffer, 0x50 bytes: the platform implementation of the abstract cVertexBuffer
// (vertexbuffer.h; PS2 analogue cPS2VertexBuffer). The PC class name is unknown: no string or RTTI names
// it (cD3DVertexBuffer is ours, UNVERIFIED). 0x04 is the base's Modifiable; the vertex data 0x08-0x2f is
// the base sVertexBufferData. Slot 0x20 (Optimise) is pure in the original (_purecall in the vtable).
// VTABLE: LEGORACERS2 0x535488
class cD3DVertexBuffer : public cVertexBuffer, public sVertexBufferData {
public:
	cD3DVertexBuffer(); // 0x4abde0
	~cD3DVertexBuffer(); // inline in display.cpp

	virtual void Delete();                                                 // 0x00 0x4e9540
	virtual int Open(int p_first, int p_count, int p_mode, int p_discard); // 0x04 0x4e9770
	virtual void Close(int p_written);                                     // 0x08 0x4e9810
	virtual void AddVertices(cSourceVertexBuffer& p_source, int p_first);        // 0x10 0x4e9960
	virtual void AddVertices(cVertexBuffer& p_other, int p_first);         // 0x0c 0x4e9b20
	virtual void Copy(cSourceVertexBuffer& p_source);                            // 0x14 0x4e9d00
	virtual void SetModifiable(int p_modifiable);                          // 0x18 0x4e9df0
	virtual void SetDirectAccess(int p_direct);                            // 0x1c 0x4e9d80
	virtual void Optimise() = 0;                                           // 0x20 pure
	virtual void* GetHardwareBuffer();                                     // 0x24 0x4ab590: the Direct3D buffer
	virtual int GetFlags();                                                // 0x28 0x4ab5a0
	virtual int GetVertexSize();                                           // 0x2c 0x4ab850
	virtual int GetNumVertices();                                          // 0x30 0x4ab5b0
	virtual int GetNumTextureCoords();                                     // 0x34 0x4ab5c0
	virtual char* GetVertexOffset(int p_index);                            // 0x38 0x4ab5d0
	virtual int GetVectorOffset();                                         // 0x3c 0x4ab5e0
	virtual int GetNormalOffset();                                         // 0x40 0x4ab5f0
	// FUNCTION: LEGORACERS2 0x49a6a0 FOLDED
	virtual int GetColourOffset() { return m_diffuseOffset; }              // 0x44 (the same body as cLegoRacer2Application::DrawOverdrawMap)
	virtual int GetTextureCoordsOffset();                                  // 0x48 0x4ab600
	virtual void SetVertex(int p_index);                                   // 0x4c 0x4ab610
	virtual void SetNextVertex();                                          // 0x50 0x4ab630
	virtual Vector* GetVector();                                           // 0x58 0x4ab640
	virtual Vector* GetVector(int p_index);                                // 0x54 0x4ab650
	virtual Vector* GetNormal();                                           // 0x60 0x4ab670
	virtual Vector* GetNormal(int p_index);                                // 0x5c 0x4ab680
	virtual cBGRA* GetColour();                                            // 0x68 0x4ab6a0
	virtual cBGRA* GetColour(int p_index);                                 // 0x64 0x4ab6b0
	virtual cTextureUV* GetTextureCoord(int p_set);                        // 0x70 0x4ab6d0
	virtual cTextureUV* GetTextureCoord(int p_index, int p_set);           // 0x6c 0x4ab6f0
	virtual void SetVector(const Vector& p_pos);                           // 0x78 0x4ab710
	virtual void SetVector(int p_index, const Vector& p_pos);              // 0x74 0x4ab730
	virtual void SetNormal(const Vector& p_normal);                        // 0x80 0x4ab760
	virtual void SetNormal(int p_index, const Vector& p_normal);           // 0x7c 0x4ab780
	virtual void SetColour(const cBGRA& p_colour);                         // 0x88 0x4ab7b0
	virtual void SetColour(int p_index, const cBGRA& p_colour);            // 0x84 0x4ab7d0
	virtual void SetTextureCoord(int p_set, const cTextureUV& p_uv);            // 0x90 0x4ab7f0
	virtual void SetTextureCoord(int p_index, int p_set, const cTextureUV& p_uv); // 0x8c 0x4ab820

	int FUN_004e9560(int p_flags, int p_count, int p_texCount, int p_dynamic);
	int FUN_004e96a0(sD3DVertexBuffer* p_entry, int p_flags, int p_count, int p_texCount, int p_dynamic);
	void FUN_004dd8d0(sSurfaceInfo* p_out); // inline, displayrender.cpp: the stream record the display binds

	// 0x04: cVertexBuffer::m_modifiable; 0x08-0x2f: sVertexBufferData (m_cursor = current vertex)
	sD3DVertexBuffer* m_entry;          // 0x30
	char* m_savedData;                  // 0x34
	int m_savedStride;                  // 0x38
	int m_unk0x3c;                      // 0x3c
	int m_first;                        // 0x40
	int m_count;                        // 0x44
	int m_entryFirst;                   // 0x48
	union {
		sVertexBufferObjectFlags m_flags; // 0x4c
		unsigned int m_flagsRaw;
	};
};

// The buffer manager is the display object at 0x58b140 (cDisplay, display.h): its arrays of vertex
// buffer objects, D3D vertex buffers, index buffers and allocation blocks, and the methods
// 0x4e9420 - 0x4e9640, 0x4e9db0, 0x4e9e10, 0x4e9fd0 and 0x4ea000.


#endif // D3DBUFFER_H
