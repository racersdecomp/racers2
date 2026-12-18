#ifndef VERTEXBUFFER_H
#define VERTEXBUFFER_H

#include "textureuv.h"

struct Vector;
class cBGRA;
class cSourceVertexBuffer; // d3dbuffer.h

// The renderer's vertex buffer: an abstract interface (PS2 DWARF: cVertexBuffer, size 8 = vptr +
// Modifiable; all 37 slots pure, slot names and order from the PS2 vtable). The renderer creates the
// platform buffer (cRenderer::CreateVertexBuffer); the PC one is d3dbuffer.h cD3DVertexBuffer (PS2
// cPS2VertexBuffer). No vtable of this class survives in the PC exe: the platform constructor
// 0x4abde0 stores only its own vptr (rpt1 probe).
// Overloads are declared in the PS2 order; MSVC groups an overload set in reverse declaration order,
// which gives the PC slot order (AddVertices(cVertexBuffer&) at 0x0c before the source form at 0x10,
// GetVector(int) at 0x54 before GetVector() at 0x58, ...).
class cVertexBuffer {
public:
	virtual void Delete() = 0;                                                   // 0x00
	virtual int Open(int p_first, int p_count, int p_mode, int p_discard) = 0;   // 0x04 lock, 1 = ok
	virtual void Close(int p_written) = 0;                                       // 0x08 unlock
	virtual void AddVertices(cSourceVertexBuffer& p_source, int p_first) = 0;          // 0x10
	virtual void AddVertices(cVertexBuffer& p_other, int p_first) = 0;           // 0x0c
	virtual void Copy(cSourceVertexBuffer& p_source) = 0;                              // 0x14
	virtual void SetModifiable(int p_modifiable) = 0;                            // 0x18
	virtual void SetDirectAccess(int p_direct) = 0;                              // 0x1c
	virtual void Optimise() = 0;                                                 // 0x20
	virtual void* GetHardwareBuffer() = 0;                                       // 0x24 IDirect3DVertexBuffer8* on PC
	virtual int GetFlags() = 0;                                                  // 0x28 vertex format bits
	virtual int GetVertexSize() = 0;                                             // 0x2c stride
	virtual int GetNumVertices() = 0;                                            // 0x30
	virtual int GetNumTextureCoords() = 0;                                       // 0x34
	virtual char* GetVertexOffset(int p_index) = 0;                              // 0x38 address of vertex p_index
	virtual int GetVectorOffset() = 0;                                           // 0x3c
	virtual int GetNormalOffset() = 0;                                           // 0x40
	virtual int GetColourOffset() = 0;                                           // 0x44
	virtual int GetTextureCoordsOffset() = 0;                                    // 0x48
	virtual void SetVertex(int p_index) = 0;                                     // 0x4c select the current vertex
	virtual void SetNextVertex() = 0;                                            // 0x50
	virtual Vector* GetVector() = 0;                                             // 0x58 current vertex
	virtual Vector* GetVector(int p_index) = 0;                                  // 0x54
	virtual Vector* GetNormal() = 0;                                             // 0x60
	virtual Vector* GetNormal(int p_index) = 0;                                  // 0x5c
	virtual cBGRA* GetColour() = 0;                                              // 0x68
	virtual cBGRA* GetColour(int p_index) = 0;                                   // 0x64
	virtual cTextureUV* GetTextureCoord(int p_set) = 0;                          // 0x70 (PS2 return type not recorded)
	virtual cTextureUV* GetTextureCoord(int p_index, int p_set) = 0;             // 0x6c
	virtual void SetVector(const Vector& p_pos) = 0;                             // 0x78
	virtual void SetVector(int p_index, const Vector& p_pos) = 0;                // 0x74
	virtual void SetNormal(const Vector& p_normal) = 0;                          // 0x80
	virtual void SetNormal(int p_index, const Vector& p_normal) = 0;             // 0x7c
	virtual void SetColour(const cBGRA& p_colour) = 0;                           // 0x88
	virtual void SetColour(int p_index, const cBGRA& p_colour) = 0;              // 0x84
	virtual void SetTextureCoord(int p_set, const cTextureUV& p_uv) = 0;              // 0x90 PS2 (int, const cTextureUV&)
	virtual void SetTextureCoord(int p_index, int p_set, const cTextureUV& p_uv) = 0; // 0x8c PS2 (int, int, const cTextureUV&)

	int m_modifiable; // 0x04 PS2 Modifiable (SetModifiable)
};

#endif // VERTEXBUFFER_H
