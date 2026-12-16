#ifndef LIGHTNING_H
#define LIGHTNING_H

#include "model.h"
#include "objectlist.h"
#include "particlepool.h"
#include "objectfactory.h"

// Unit 0x4fc750 - 0x4fdd10: "cLightning", a game object that draws up to four jagged bolts between
// two points (texture "lightning.tga", a flare "big_flare.tga" at both ends). Each bolt is a
// camera-facing ribbon of quads whose points wander along a Bezier curve (GetBezierPoint) and are
// displaced by a sine wave. All names are guesses from behaviour.

// The renderer gpRenderer (the sound/graphics device wrapper) as this unit uses it: its
// vertex buffer objects.
class cLightningVertexBuffer {
public:
	virtual void Delete() = 0;
	virtual int Open(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void Close(int p_flag) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void Copy() = 0;
	virtual void SetModifiable() = 0;
	virtual void SetDirectAccess() = 0;
	virtual void Optimise() = 0;
	virtual void GetHardwareBuffer() = 0;
	virtual void GetFlags() = 0;
	virtual int GetVertexSize() = 0; // vertex size
	virtual void GetNumVertices() = 0;
	virtual void GetNumTextureCoords() = 0;
	virtual int GetVertexOffset(int p_a) = 0; // start of the locked data
	virtual int GetVectorOffset() = 0; // offset of the position within a vertex
	virtual void GetNormalOffset() = 0;
	virtual void GetColourOffset() = 0;
	virtual void GetTextureCoordsOffset() = 0;
	virtual void SetVertex(int p_index) = 0; // seek
	virtual void SetNextVertex() = 0; // next vertex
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
	virtual void SetTextureCoord(int p_stage, const cTextureUV& p_uv) = 0; // set the texture coordinates of the current vertex
};

// Material description handed to the renderer's LoadMaterial: four zeroed vectors, four 1.0 values
// (diffuse white?), 0, 0 and the constant 4. 0x58 bytes.
struct sLightningMaterial {
	sLightningMaterial() { for (int i = 0; i < 22; i++) m_dw[i] = 0; }

	int m_dw[22];
};

// Description of a lightning object, 0x70 bytes; the object keeps a copy at +0x2038.
struct sLightningDesc {
	sLightningDesc() : m_head(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)) {}

	sInitCObject m_head; // 0x00
	Vector m_start;            // 0x34
	Vector m_end;              // 0x40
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
class cLightningThread {
public:
	cLightningThread() : m_unk0x7c8(0) {}

	void Initialise(sLightningDesc& p_desc, int p_material, int p_texture); // build the mesh
	void UpdateBezier(int p_init);                                              // next set of random control points
	int Update();                                                         // update the points, 1
	void UpdateVertexBuffer();                                                        // write the vertices
	void Render();                                                        // cull and draw
	void Shutdown();                                                        // free the mesh

	Vector m_unk0x000[0x40];        // 0x000 two curves of 0x20 points
	Vector m_unk0x300[0x20];        // 0x300 current offsets
	Vector m_unk0x480[0x20];        // 0x480 per-frame change of the offsets
	int m_unk0x600;                 // 0x600 frames left before new control points
	int m_unk0x604;                 // 0x604 frames per curve
	int m_unk0x608;                 // 0x608 which curve is the newer
	sLightningDesc* m_desc;         // 0x60c
	Vector m_unk0x610[0x20];        // 0x610 points of the bolt
	Vector m_unk0x790;               // 0x790 side vector
	Vector m_unk0x79c;               // 0x79c up vector
	Vector m_unk0x7a8;               // 0x7a8 centre
	float m_unk0x7b4;               // 0x7b4 bounding radius
	float m_unk0x7b8;               // 0x7b8 wave phase
	float m_unk0x7bc;               // 0x7bc wave phase per update
	float m_unk0x7c0;               // 0x7c0 wave phase per point
	int m_unk0x7c4;                 // 0x7c4 vertices are up to date
	cRenderGroup* m_unk0x7c8;         // 0x7c8
	int m_unk0x7cc;                 // 0x7cc 4 * points - 4
	int m_unk0x7d0;                 // 0x7d0 4 * points
	Matrix m_unk0x7d4;           // 0x7d4 columns: side, direction, up
};

// SIZE 0x20c0
// VTABLE: LEGORACERS2 0x537244
class cLightning : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cLightning(sObjectDesc* p_desc); // 0x4fd630, out of line

	virtual void InitialiseObject();           // 0x4fd730
	virtual int UpdateObject(float p_time);  // VTable0x18: 0x4fda30
	virtual void ShutDownObject();           // 0x4fdc10
	virtual void Render();           // 0x4fdb20
	virtual void RenderDirectly(void* p_a);      // VTable0x34: 0x4fdbd0

	cLightningThread m_unk0x058[4];   // 0x058
	sLightningDesc m_desc;          // 0x2038
	int m_unk0x20a8;                // 0x20a8 material
	int m_unk0x20ac;                // 0x20ac bolt texture
	int m_unk0x20b0;                // 0x20b0 flare texture
	int m_unk0x20b4;                // 0x20b4 visible this frame
	cParticle* m_unk0x20b8[2]; // 0x20b8 flares at the two ends
};

// VTABLE: LEGORACERS2 0x537294
class cRegisterLightning : public cObjectFactory {
public:
	cRegisterLightning(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4fdce0
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cLightning((sObjectDesc*) p_desc); }
};

extern cObjectFactory* g_unk0x54b974;

#endif // LIGHTNING_H
