#ifndef WATERFALL_H
#define WATERFALL_H

#include "effectsmanager.h"
#include "model.h"
#include "modelinstance.h"
#include "objectlist.h"
#include "particlepool.h"

// Unit 0x4ce3a0 - 0x4d0b40: two effect objects, cWaterFall and cSteamPoint (factory strings
// "cWaterFall" at 0x54aaf8 and "cSteamPoint" at 0x54ab1c, particle allocation tag
// "Steam point particles"). Both draw sprites from the particle pool (gParticleManager). The member
// names are guesses from behaviour.

#include "objflags.h"
extern char g_unk0x553888[];

// Description of a waterfall, 0x7c bytes (the object keeps a copy at +0x58).
// SIZE 0x7c
struct sWaterFallDesc : public sInitCObject {
	sWaterFallDesc()
		: sInitCObject(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888))
	{
	}

	String24 m_source;            // 0x34 name of the object whose model gives the path of the fall
	int m_mode;                  // 0x4c 0 - 3: direction in which the texture scrolls
	unsigned char m_color[4];    // 0x50 r, g, b, a
	float m_intensity;           // 0x54 0 - 1
	float m_scroll[2];           // 0x58 texture scroll per update
	String24 m_second;            // 0x60 name of the water sheet the fall lands in
	float m_scale;               // 0x78
};

// A vertex of the path of the fall, with the direction it faces and the distance to the previous one.
// SIZE 0x1c
struct sWaterFallPoint {
	Vector m_pos;   // 0x00
	Vector m_dir;   // 0x0c
	float m_dist;  // 0x18
};

// Vertex buffer of a model mesh, as cWaterFall reads it (cVertexBuffer in model.h types some
// of these slots differently).
class cWaterFallVertices {
public:
	virtual void Delete() = 0;
	virtual int Open(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void Close(int p_flag) = 0;                                      // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void Copy() = 0;
	virtual void SetModifiable() = 0;
	virtual void SetDirectAccess() = 0;
	virtual void Optimise() = 0;
	virtual void GetHardwareBuffer() = 0;
	virtual void GetFlags() = 0;
	virtual int GetVertexSize() = 0; // vertex size
	virtual int GetNumVertices() = 0; // vertex count
	virtual int GetNumTextureCoords() = 0; // texture coordinate sets
	virtual char* GetVertexOffset(int p_index) = 0; // vertex data
	virtual void GetVectorOffset() = 0;
	virtual void GetNormalOffset() = 0;
	virtual void GetColourOffset() = 0;
	virtual int GetTextureCoordsOffset() = 0; // offset of the texture coordinates
	virtual void SetVertex() = 0;
	virtual void SetNextVertex() = 0;
	virtual float* GetVector(int p_index) = 0; // position of a vertex
	virtual void VTable0x58() = 0;
	virtual float* GetNormal(int p_index) = 0; // normal of a vertex
};

// SIZE 0x4dc
// VTABLE: LEGORACERS2 0x5368fc
class cWaterFall : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWaterFall(sObjectDesc* p_desc);

	void InitialiseObject();           // slot 4 (0x4ce500): create the textures, find the model, build the path
	int UpdateObject(float p_time);  // VTable0x18: slot 6 (0x4ce6c0): update
	void ShutDownObject();           // slot 7 (0x4ce5f0): release the particles and textures
	void Render();           // slot 12 (0x4cfc00): queue for drawing
	void RenderDirectly(void* p_a);      // VTable0x34: slot 13 (0x4cfcf0): draw the particles

	void FreeParticles();
	void FindWaterfallEdges(int p_unused);
	void UpdateModel();
	void GetEdgePosition(float p_distance, int& p_segment, float& p_fraction);
	void CreateWaterSplashes();
	void UpdateWaterSplashes();
	void CreateWaterDrops();
	void UpdateWaterDrops();

	sWaterFallDesc m_desc;                // 0x058
	cObject* m_target;                    // 0x0d4 object found by m_desc.m_source
	cObject* m_target2;                   // 0x0d8 object found by m_desc.m_second
	cParticle* m_spray[0x20];      // 0x0dc
	cParticle* m_drops[0x20];      // 0x15c
	cParticle* m_splash[0x40];     // 0x1dc
	sWaterFallPoint m_points[16];         // 0x2dc
	int m_numPoints;                      // 0x49c
	int m_texDrop;                        // 0x4a0 water droplet texture
	int m_texSmoke;                       // 0x4a4 smoke texture
	float m_minY;                         // 0x4a8
	float m_length;                       // 0x4ac total length of the path
	float m_scrollU;                      // 0x4b0
	float m_scrollV;                      // 0x4b4
	float m_radius;                       // 0x4b8
	int m_numSpray;                       // 0x4bc
	int m_numDrops;                       // 0x4c0
	int m_numSplash;                      // 0x4c4
	cBGRA m_color;                   // 0x4c8
	Vector m_centre;                       // 0x4cc
	int m_unk0x4d8;                       // 0x4d8 result of cApplication::VTable0x14 (development build)
};

// Description of a steam point, 0xa0 bytes (the object keeps a copy at +0x58).
// SIZE 0xa0
struct sSteamPointDesc : public sInitCObject {
	sSteamPointDesc()
		: sInitCObject(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_unk0x553888))
	{
	}

	Vector m_pos;              // 0x34
	Quaternion m_rot;              // 0x40
	unsigned char m_color[4]; // 0x50 r, g, b, a
	float m_unk0x54;          // 0x54 size
	float m_unk0x58;          // 0x58
	float m_unk0x5c;          // 0x5c
	float m_unk0x60;          // 0x60
	float m_unk0x64;          // 0x64 height
	float m_unk0x68;          // 0x68 particle count / 16
	float m_unk0x6c;          // 0x6c speed
	float m_unk0x70;          // 0x70
	float m_unk0x74;          // 0x74 opacity
	String24 m_target;         // 0x78 name of the object the point is attached to
	Vector m_offset;           // 0x90 offset from that object
	int m_unk0x9c;            // 0x9c nonzero = visible
};

// SIZE 0x150
// VTABLE: LEGORACERS2 0x53696c
class cSteamPoint : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cSteamPoint(sObjectDesc* p_desc);

	void InitialiseObject();           // slot 4 (0x4d02e0)
	int UpdateObject(float p_time);  // VTable0x18: slot 6 (0x4d0480): update
	void ShutDownObject();           // slot 7 (0x4d0400)
	void Render();           // slot 12 (0x4d0890): queue for drawing
	void RenderDirectly(void* p_a);      // VTable0x34: slot 13 (0x4d0940): draw the particles

	void AttachToObject(cAtomPhysics* p_object, const Vector& p_offset); // attach to the physics part of an object
	void UpdatePosAndOri();

	sSteamPointDesc m_desc;               // 0x058
	cParticle** m_particles;       // 0x0f8
	int m_numParticles;                   // 0x0fc
	int m_texture;                        // 0x100
	cBGRA m_color;                   // 0x104
	cBGRA m_color2;                  // 0x108
	Vector m_velocity;                     // 0x10c
	Vector m_velocity2;                    // 0x118
	Vector m_centre;                       // 0x124
	float m_radius;                       // 0x130
	float m_rate;                         // 0x134
	int m_unk0x138;                       // 0x138
	int m_unk0x13c;                       // 0x13c
	int m_unk0x140;                       // 0x140
	int m_unk0x144;                       // 0x144
	int m_unk0x148;                       // 0x148
	cAtomPhysics* m_attached;                 // 0x14c
};

#endif // WATERFALL_H
