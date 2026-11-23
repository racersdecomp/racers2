#ifndef V4RENDERER_H
#define V4RENDERER_H

#include "maths.h"
#include "overlay.h"
#include "model.h"

// The renderer gpRenderer as the sun flare, shooting stars and geyser units use it: the slots
// they call are typed, the rest are placeholders. (model.h's cRenderer and the other
// per-unit views declare different subsets.)
typedef cIndexBufferView cV4IndexBuffer;

class cV4Renderer {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c(Quaternion* p_rot, Vector* p_pos) = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0; // begin the screen pass
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void* VTable0x44(int p_a, int p_size, int p_b, int p_c) = 0; // create a vertex buffer
	virtual void VTable0x48(cRenderGroup* p_mesh) = 0; // register a mesh
	virtual void VTable0x4c(cRenderGroup* p_mesh) = 0; // draw a mesh
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual float VTable0x60(Vector* p_world, float* p_screen) = 0; // project, returns the depth
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0; // set up the camera transform
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90() = 0;
	virtual void VTable0x94() = 0;
	virtual void VTable0x98() = 0;
	virtual void VTable0x9c() = 0;
	virtual void VTable0xa0() = 0;
	virtual void VTable0xa4() = 0;
	virtual void VTable0xa8() = 0;
	virtual int VTable0xac(float p_x, float p_y, int* p_visible) = 0; // screen point visibility
	virtual void VTable0xb0() = 0;
	virtual void VTable0xb4() = 0;
	virtual void VTable0xb8() = 0;
	virtual void VTable0xbc() = 0;
	virtual void VTable0xc0() = 0;
	virtual void VTable0xc4() = 0;
	virtual void VTable0xc8() = 0;
	virtual void VTable0xcc() = 0;
	virtual void VTable0xd0() = 0;
	virtual void VTable0xd4() = 0;
	virtual void VTable0xd8() = 0;
	virtual void VTable0xdc() = 0;
	virtual void VTable0xe0() = 0;
	virtual void VTable0xe4() = 0;
	virtual void VTable0xe8() = 0;
	virtual void VTable0xec() = 0;
	virtual void VTable0xf0() = 0;
	virtual void VTable0xf4() = 0;
	virtual void VTable0xf8() = 0;
	virtual void VTable0xfc() = 0;
	virtual cV4IndexBuffer* VTable0x100(int p_a, int p_count) = 0; // create an index buffer

	char m_unk0x04[0x4d0 - 4];
	int m_detail;  // 0x4d0
	int m_detail2; // 0x4d4
};

// A vertex buffer as the shooting stars and the geyser fill it.
class cV4VertexBuffer {
public:
	virtual void VTable0x00() = 0;
	virtual int VTable0x04(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void VTable0x08(int p_flag) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c(int p_flag) = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c(int p_index) = 0; // seek
	virtual void VTable0x50() = 0; // next vertex
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78(Vector* p_pos) = 0; // position of the current vertex
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88(unsigned int* p_color) = 0; // colour of the current vertex
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90(int p_stage, sVec2* p_uv) = 0; // texture coordinates of the current vertex
};

#endif // V4RENDERER_H
