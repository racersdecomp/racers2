#ifndef D3DBUFFER_H
#define D3DBUFFER_H

#include <d3d8.h>


// Direct3D 8 vertex and index buffer management (0x4e9400 - 0x4ea420). The class names are guesses.

// A block of memory that D3D buffer data is carved out of, 0x14 bytes.
struct sD3DAlloc {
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
};

// One Direct3D index buffer, 0x30 bytes. Only some members are known.
// VTABLE: LEGORACERS2 0x535538
class sD3DIndexBuffer {
public:
	virtual void VTable0x00();
	virtual int VTable0x04(int p_a, int p_b, int p_c);
	virtual void VTable0x08(int p_a, int p_b);
	virtual void VTable0x0c();
	virtual void FUN_004e9fa0(int p_a);
	virtual void VTable0x14();
	virtual void* VTable0x18(); // 0x4ab850: return m_buffer (no arguments, plain ret)

	int FUN_004e9ef0();
	void FUN_004e9f20();
	void FUN_004e9f40();

	int m_count;                       // 0x04
	char m_unk0x08[4];
	void* m_unk0x0c;                   // 0x0c
	void* m_data;                      // 0x10
	void* m_unk0x14;                   // 0x14
	IDirect3DIndexBuffer8* m_buffer;   // 0x18
	char m_unk0x1c[4];
	sD3DAlloc* m_alloc;                // 0x20
	char m_unk0x24[8];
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
	void FUN_004b5f10(unsigned short p_flags, short p_count, int p_texCount, int p_align); // lay out the vertex (aitrack.cpp)

	int m_positionOffset;       // 0x00
	int m_normalOffset;         // 0x04
	int m_diffuseOffset;        // 0x08
	int m_texCoordOffset;       // 0x0c
	int m_stride;               // 0x10
	int m_texCount;             // 0x14
	unsigned short m_flags;     // 0x18
	unsigned short m_count;     // 0x1a
	char m_unk0x1c[4];
	char* m_data;               // 0x20
	char* m_cursor;             // 0x24
};

// Vertex buffer object, 0x50 bytes. The class has 37 virtual functions; slots 8 and up belong to
// a base class that is not decompiled (0x4ab5xx).
// VTABLE: LEGORACERS2 0x535488
class cVertexBuffer {
public:
	virtual void FUN_004e9540();
	virtual int FUN_004e9770(int p_first, int p_count, int p_mode, int p_discard);
	virtual void FUN_004e9810(int p_flag);
	virtual void FUN_004e9b20(cVertexBuffer* p_other, int p_first);
	virtual void FUN_004e9960(sVertexSource* p_source, int p_first);
	virtual void FUN_004e9d00(sD3DSource* p_other);
	virtual void FUN_004e9df0(int p_a);
	virtual void FUN_004e9d80(int p_a);
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual int VTable0x28();
	virtual int VTable0x2c();
	virtual int VTable0x30();
	virtual int VTable0x34();
	virtual void* VTable0x38(int p_a);
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c(int p_a);
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void* VTable0x58();
	virtual void VTable0x5c();
	virtual void* VTable0x60();
	virtual void VTable0x64();
	virtual void* VTable0x68();
	virtual void VTable0x6c();
	virtual void* VTable0x70(int p_a);
	virtual void VTable0x74();
	virtual void VTable0x78(void* p_a);
	virtual void VTable0x7c();
	virtual void VTable0x80(void* p_a);
	virtual void VTable0x84();
	virtual void VTable0x88(void* p_a);
	virtual void VTable0x8c();
	virtual void VTable0x90(int p_a, void* p_b);

	int FUN_004e9560(int p_flags, int p_count, int p_texCount, int p_dynamic);
	int FUN_004e96a0(sD3DVertexBuffer* p_entry, int p_flags, int p_count, int p_texCount, int p_dynamic);

	int m_unk0x04;                      // 0x04
	int m_unk0x08;                      // 0x08
	int m_unk0x0c;                      // 0x0c
	int m_unk0x10;                      // 0x10
	int m_unk0x14;                      // 0x14
	int m_stride;                       // 0x18
	int m_texCount;                     // 0x1c
	unsigned short m_unk0x20;           // 0x20
	unsigned short m_unk0x22;           // 0x22
	char m_unk0x24[4];
	char* m_data;                       // 0x28
	char m_unk0x2c[4];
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

// Argument of cDisplay::FUN_004e9db0; only some members are known.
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

extern IDirect3DDevice8* g_unk0x58b8f0; // cDisplay::m_device (0x58b140 + 0x7b0)
extern int g_unk0x653010;

#endif // D3DBUFFER_H
