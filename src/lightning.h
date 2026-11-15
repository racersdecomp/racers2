#ifndef LIGHTNING_H
#define LIGHTNING_H

#include "camera.h"
#include "model.h"
#include "objectlist.h"
#include "overlay.h"
#include "particlepool.h"

extern char g_unk0x553888[]; // ""

// Unit 0x4fc750 - 0x4fdd10: "cLightning", a game object that draws up to four jagged bolts between
// two points (texture "lightning.tga", a flare "big_flare.tga" at both ends). Each bolt is a
// camera-facing ribbon of quads whose points wander along a Bezier curve (FUN_0050d890) and are
// displaced by a sine wave. All names are guesses from behaviour.

// The renderer g_unk0x549dfc (the sound/graphics device wrapper) as this unit uses it: its
// vertex buffer objects.
class cLightningVertexBuffer {
public:
	virtual void VTable0x00() = 0;
	virtual int VTable0x04(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void VTable0x08(int p_flag) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual int VTable0x2c() = 0; // vertex size
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual int VTable0x38(int p_a) = 0; // start of the locked data
	virtual int VTable0x3c() = 0; // offset of the position within a vertex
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
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90(int p_stage, sVec2* p_uv) = 0; // set the texture coordinates of the current vertex
};

class cLightningRenderer {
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
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual cLightningVertexBuffer* VTable0x44(int p_a, int p_size, int p_b, int p_c) = 0; // create a vertex buffer
	virtual void VTable0x48(sModelMesh* p_mesh) = 0; // register a mesh
	virtual void VTable0x4c(sModelMesh* p_mesh) = 0; // draw a mesh
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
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
	virtual void VTable0xac() = 0;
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
	virtual cIndexBufferView* VTable0x100(int p_a, int p_b) = 0; // create an index buffer

	// Non-virtual renderer methods (declared on model.h's cUnk0x549dfcView / effectsmanager.h).
	int FUN_004c0770(const struct sLightningMaterial* p_desc, int p_unk); // create a material, stub_u22
	int FUN_004c0b70(const char* p_name, int p_a, int p_b, int p_c, int p_d) // load a texture
	{
		return ((cUnk0x549dfcView*) this)->FUN_004c0b70(p_name, p_a, p_b, p_c, p_d);
	}
	void FUN_004c0ee0(int p_tex, int p_flag) { ((cUnk0x549dfcView*) this)->FUN_004c0ee0(p_tex, p_flag); }
	void FUN_004c1050(int p_material) { ((cUnk0x549dfcView*) this)->FUN_004c1050(p_material); }
	int FUN_004bdf00(const sVec3* p_pos) { return ((cUnk0x549dfcView*) this)->FUN_004bdf00((sVec3*) p_pos); }

	char m_unk0x04[0x78];       // 0x04
	class cLightningQueue* m_unk0x7c; // 0x7c
};

// Draw queue, renderer +0x7c (see cUnk0x549dfcQueue in effectsmanager.h).
class cLightningQueue {
public:
	virtual void VTable0x00(int p_type, int p_a, void* p_item, int p_b) = 0; // queue an item
};

// Material description handed to the renderer's FUN_004c0770: four zeroed vectors, four 1.0 values
// (diffuse white?), 0, 0 and the constant 4. 0x58 bytes.
struct sLightningMaterial {
	sLightningMaterial() { for (int i = 0; i < 22; i++) m_dw[i] = 0; }

	int m_dw[22];
};

// Description of a lightning object, 0x70 bytes; the object keeps a copy at +0x2038.
struct sLightningDesc {
	sLightningDesc() : m_head(0, sName24("NoName"), sName24(g_unk0x553888)) {}

	sObjectDescHeader m_head; // 0x00
	sVec3 m_start;            // 0x34
	sVec3 m_end;              // 0x40
	int m_numBolts;           // 0x4c 1 - 4
	int m_numPoints;          // 0x50 points per bolt, at most 0x20
	float m_unk0x54;          // 0x54 width of the ribbon
	float m_unk0x58;          // 0x58 base amplitude of the wave
	float m_unk0x5c;          // 0x5c extent of the random control points
	float m_unk0x60;          // 0x60 seconds per bolt shape
	float m_unk0x64;          // 0x64 random scatter of the points
	float m_unk0x68;          // 0x68 chance of being visible in a frame (1.0 = always)
	float m_unk0x6c;          // 0x6c flare size
};

// One bolt, 0x7f8 bytes (four per object).
class cLightningBolt {
public:
	cLightningBolt() : m_unk0x7c8(0) {}

	void FUN_004fc770(sLightningDesc* p_desc, int p_material, int p_texture); // build the mesh
	void FUN_004fcba0(int p_init);                                              // next set of random control points
	int FUN_004fce60();                                                         // update the points, 1
	void FUN_004fd400();                                                        // write the vertices
	void FUN_004fd580();                                                        // cull and draw
	void FUN_004fd600();                                                        // free the mesh

	sVec3C m_unk0x000[0x40];        // 0x000 two curves of 0x20 points
	sVec3C m_unk0x300[0x20];        // 0x300 current offsets
	sVec3C m_unk0x480[0x20];        // 0x480 per-frame change of the offsets
	int m_unk0x600;                 // 0x600 frames left before new control points
	int m_unk0x604;                 // 0x604 frames per curve
	int m_unk0x608;                 // 0x608 which curve is the newer
	sLightningDesc* m_desc;         // 0x60c
	sVec3C m_unk0x610[0x20];        // 0x610 points of the bolt
	sVec3 m_unk0x790;               // 0x790 side vector
	sVec3 m_unk0x79c;               // 0x79c up vector
	sVec3 m_unk0x7a8;               // 0x7a8 centre
	float m_unk0x7b4;               // 0x7b4 bounding radius
	float m_unk0x7b8;               // 0x7b8 wave phase
	float m_unk0x7bc;               // 0x7bc wave phase per update
	float m_unk0x7c0;               // 0x7c0 wave phase per point
	int m_unk0x7c4;                 // 0x7c4 vertices are up to date
	sModelMesh* m_unk0x7c8;         // 0x7c8
	int m_unk0x7cc;                 // 0x7cc 4 * points - 4
	int m_unk0x7d0;                 // 0x7d0 4 * points
	sMatrix33 m_unk0x7d4;           // 0x7d4 columns: side, direction, up
};

// SIZE 0x20c0
// VTABLE: LEGORACERS2 0x537244
class cLightning : public cObject {
public:
	cLightning(sObjectDesc* p_desc); // 0x4fd630, out of line

	virtual void FUN_004a2f10();           // 0x4fd730
	virtual int VTable0x18(float p_time);  // 0x4fda30
	virtual void FUN_004a2fe0();           // 0x4fdc10
	virtual void FUN_004aa790();           // 0x4fdb20
	virtual void VTable0x34(int p_a);      // 0x4fdbd0

	cLightningBolt m_unk0x058[4];   // 0x058
	sLightningDesc m_desc;          // 0x2038
	int m_unk0x20a8;                // 0x20a8 material
	int m_unk0x20ac;                // 0x20ac bolt texture
	int m_unk0x20b0;                // 0x20b0 flare texture
	int m_unk0x20b4;                // 0x20b4 visible this frame
	sUnk0x67a318Node* m_unk0x20b8[2]; // 0x20b8 flares at the two ends
};

// VTABLE: LEGORACERS2 0x537294
class cLightningFactory : public cObjectFactory {
public:
	cLightningFactory(const char* p_name) : cObjectFactory(p_name) {}

	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc); // 0x4fdce0
};

// Bezier curve through 8 control points (the Bernstein sum), another unit (0x50d890).
void FUN_0050d890(const sVec3* p_points, int p_count, float p_t, sVec3* p_out);

// Sine table of 256 entries shared by several units, built on first use (0x578cc0, flag 0x5790c0).
extern float g_unk0x578cc0[0x100];
extern int g_unk0x5790c0;

#endif // LIGHTNING_H
