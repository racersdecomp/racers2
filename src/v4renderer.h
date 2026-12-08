#ifndef V4RENDERER_H
#define V4RENDERER_H

#include "maths.h"
#include "overlay.h"
#include "model.h"

// The renderer gpRenderer as the sun flare, shooting stars and geyser units use it: the slots
// they call are typed, the rest are placeholders. (model.h's cRenderer and the other
// per-unit views declare different subsets.)
typedef cIndexBufferView cV4IndexBuffer;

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
