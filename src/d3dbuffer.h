#ifndef D3DBUFFER_H
#define D3DBUFFER_H

#include <d3d8.h>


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

// The data half of an index buffer, 0x18 bytes: the base class of sD3DIndexBuffer, vtable 0x53551c
// (slot 0 frees owned data, the other six slots are pure virtual). Evidence: sD3DIndexBuffer's inlined
// destructor in cDisplay::FUN_004ab470 stores 0x535538, runs its own release, then stores 0x53551c and
// runs this class's release (0x4ab560's body); the constructor 0x4abe30 clears m_type (+0x08) first.
// The slots carry sD3DIndexBuffer's names and signatures so that its functions override them.
// VTABLE: LEGORACERS2 0x53551c
class cIndexBufferBase {
public:
	cIndexBufferBase() : m_type(0) {}
	~cIndexBufferBase(); // inline in display.cpp

	virtual void VTable0x00();                                          // 0x4ab560: free owned data
	virtual int VTable0x04(int p_start, int p_count, int p_unused) = 0; // lock
	virtual void VTable0x08(int p_mode, int p_unused) = 0;              // unlock
	virtual void VTable0x0c(unsigned int p_flag) = 0;
	virtual void FUN_004e9fa0(int p_a) = 0;
	virtual void VTable0x14() = 0;
	virtual void* VTable0x18() = 0;

	int m_count;      // 0x04
	int m_type;       // 0x08 1: m_data is heap memory owned by the object
	int m_primType;   // 0x0c primitive type (the first argument of cRenderer::VTable0x100)
	void* m_data;     // 0x10
	void* m_unk0x14;  // 0x14 end of the data written so far
};

// One Direct3D index buffer, 0x30 bytes. Only some members are known.
// VTABLE: LEGORACERS2 0x535538
class sD3DIndexBuffer : public cIndexBufferBase {
public:
	sD3DIndexBuffer(); // 0x4abe30, called from the display's constructor
	~sD3DIndexBuffer(); // inline in display.cpp

	virtual void VTable0x00();                          // 0x4ab860: release the D3D buffer and the allocation
	virtual int VTable0x04(int p_start, int p_count, int p_unused); // 0x4ab890: lock
	virtual void VTable0x08(int p_mode, int p_unused);  // 0x4ab900: unlock (mode 1: written)
	virtual void VTable0x0c(unsigned int p_flag);       // 0x4ab9c0: sets bit 4
	virtual void FUN_004e9fa0(int p_a);
	virtual void VTable0x14() = 0; // pure in the original (_purecall in the vtable)
	virtual void* VTable0x18() { return m_buffer; } // 0x4ab850 (shared with cVertexBuffer::VTable0x2c)

	int FUN_004e9ef0();
	void FUN_004e9f20();
	void FUN_004e9f40();

	IDirect3DIndexBuffer8* m_buffer;   // 0x18
	void* m_saved;                     // 0x1c m_data while the buffer is locked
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

// Source buffer passed to FUN_004e9d00; only the data pointer at 0x20 is known.
struct sD3DSource {
	char m_unk0x00[0x20];
	char* m_data; // 0x20
};

// Description of vertex data in memory, read by FUN_004e9960.
struct sVertexSource {
	// FUNCTION: LEGORACERS2 0x4b5f10
	void Setup(unsigned int p_flags, short p_count, int p_texCount, int p_align) // lay out the vertex (aitrack.cpp)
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

// The vertex data of a vertex buffer object: sVertexSource as cVertexBuffer's base at +0x08. Evidence:
// the inlined cVertexBuffer destructor in 0x4ab470 converts `this ? this + 8 : 0` and then frees m_data
// when owned (this base's destructor, written there by hand: see display.cpp); the constructor 0x4abde0
// stores the layout of format 0xb (position, normal, one texture set, stride 0x20) before the vtable.
struct sVertexBufferData : public sVertexSource {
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
	~sVertexBufferData(); // inline in display.cpp
};

// The dword at +0x04 of a vertex buffer object (never set by the constructor). In the original this is
// probably the data of an abstract interface base (model.h cVertexBufferView: vtable + this dword) whose
// vtable store the compiler dropped (UNVERIFIED); a plain base gives the same layout.
struct sVertexBufferHead {
	int m_unk0x04; // 0x04
};

// Vertex buffer object, 0x50 bytes. The class has 37 virtual functions; slots 8 and up belong to
// a base class that is not decompiled (0x4ab5xx). The vertex data 0x08-0x2f is the base sVertexBufferData.
// VTABLE: LEGORACERS2 0x535488
class cVertexBuffer : public sVertexBufferHead, public sVertexBufferData {
public:
	cVertexBuffer(); // 0x4abde0
	~cVertexBuffer(); // inline in display.cpp

	virtual void FUN_004e9540();
	virtual int FUN_004e9770(int p_first, int p_count, int p_mode, int p_discard);
	virtual void FUN_004e9810(int p_flag);
	virtual void FUN_004e9b20(cVertexBuffer* p_other, int p_first);
	virtual void FUN_004e9960(sVertexSource* p_source, int p_first);
	virtual void FUN_004e9d00(sD3DSource* p_other);
	virtual void FUN_004e9df0(int p_a);
	virtual void FUN_004e9d80(int p_a);
	virtual void VTable0x20() = 0; // pure
	virtual IDirect3DVertexBuffer8* VTable0x24();           // 0x4ab590: the Direct3D buffer
	virtual int VTable0x28();                               // 0x4ab5a0: m_unk0x20
	virtual int VTable0x2c();                               // 0x4ab850: m_stride
	virtual int VTable0x30();                               // 0x4ab5b0: m_unk0x22 (vertex count)
	virtual int VTable0x34();                               // 0x4ab5c0: m_texCount
	virtual void* VTable0x38(int p_index);                  // 0x4ab5d0: address of vertex p_index
	virtual int VTable0x3c();                               // 0x4ab5e0: offset of the position
	virtual int VTable0x40();                               // 0x4ab5f0: offset of the normal
	// FUNCTION: LEGORACERS2 0x49a6a0 FOLDED
	virtual int VTable0x44() { return m_diffuseOffset; }    // 0x49a6a0 (the same body as cLegoRacer2Application::VTable0x34)
	virtual int VTable0x48();                               // 0x4ab600: offset of the texture coordinates
	virtual void VTable0x4c(int p_index);                   // 0x4ab610: select the current vertex
	virtual void VTable0x50();                              // 0x4ab630: advance the current vertex
	virtual void* VTable0x54(int p_index);                  // 0x4ab650: position of vertex p_index
	virtual void* VTable0x58();                             // 0x4ab640: position of the current vertex
	virtual void* VTable0x5c(int p_index);                  // 0x4ab680: normal of vertex p_index
	virtual void* VTable0x60();                             // 0x4ab670: normal of the current vertex
	virtual void* VTable0x64(int p_index);                  // 0x4ab6b0: diffuse of vertex p_index
	virtual void* VTable0x68();                             // 0x4ab6a0: diffuse of the current vertex
	virtual void* VTable0x6c(int p_index, int p_set);       // 0x4ab6f0: texture coordinates of vertex p_index
	virtual void* VTable0x70(int p_set);                    // 0x4ab6d0: texture coordinates of the current vertex
	virtual void VTable0x74(int p_index, const void* p_src); // 0x4ab730: set the position of vertex p_index
	virtual void VTable0x78(const void* p_src);              // 0x4ab710: set the position of the current vertex
	virtual void VTable0x7c(int p_index, const void* p_src); // 0x4ab780: set the normal
	virtual void VTable0x80(const void* p_src);              // 0x4ab760
	virtual void VTable0x84(int p_index, const void* p_src); // 0x4ab7d0: set the diffuse colour
	virtual void VTable0x88(const void* p_src);              // 0x4ab7b0
	virtual void VTable0x8c(int p_index, int p_set, const void* p_src); // 0x4ab820: set texture coordinates
	virtual void VTable0x90(int p_set, const void* p_src);   // 0x4ab7f0

	int FUN_004e9560(int p_flags, int p_count, int p_texCount, int p_dynamic);
	int FUN_004e96a0(sD3DVertexBuffer* p_entry, int p_flags, int p_count, int p_texCount, int p_dynamic);

	// 0x04: sVertexBufferHead; 0x08-0x2f: sVertexBufferData (m_cursor = current vertex)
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

// Argument of cDisplay::VTable0x48; only some members are known.
struct sVertexBufferInfo {
	char m_unk0x00[7];
	unsigned char m_unk0x07;   // 0x07
	char m_unk0x08[4];
	cVertexBuffer* m_unk0x0c;  // 0x0c
	char m_unk0x10[4];
	unsigned int m_unk0x14;    // 0x14
};

// The buffer manager is the display object at 0x58b140 (cDisplay, display.h): its arrays of vertex
// buffer objects, D3D vertex buffers, index buffers and allocation blocks, and the methods
// 0x4e9420 - 0x4e9640, 0x4e9db0, 0x4e9e10, 0x4e9fd0 and 0x4ea000.


#endif // D3DBUFFER_H
