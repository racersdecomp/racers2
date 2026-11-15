#ifndef AITRACK_H
#define AITRACK_H

#include "generalmobile.h"

#include "model.h"
#include "objectfactory.h"
#include "vec3init.h"
#include "visualise.h"

// Unit 0x4b4ef0 - 0x4b7530: the AI track description and the kill volumes.
//
// AI track: cAISupervisor (one per track, parent of the sections), cAISection (a stretch of track
// with up to 8 predecessors / successors and 8 quads describing its centre line) and cAIQuad (a
// debug quad, drawn as a textured model in development builds). Racing AI controllers (the
// 0x453330 unit) find where they are on the track with the helper functions of cAISupervisor
// (0x4b6230 - 0x4b6bc0), which take section pointers and quad indices by reference.
//
// Kill volumes: cKillSphere and cKillBox register with cKillSphereSupervisor (looked up by the name
// "KillSphereSupervisor"); FUN_004b55c0 asks whether a point is inside any of them.
//
// Class names are guesses taken from the factory names (cAISupervisor, cAISection, cAIQuad,
// cKillSphere, cKillBox, cKillSphereSupervisor).

class cAISupervisor;
class cAISection;
class cKillSphere;
class cKillBox;

// ---------------------------------------------------------------------------
// Kill volumes
// ---------------------------------------------------------------------------

// Description of a cKillSphere (the common head, then the sphere at 0x34).
struct sKillSphereDesc {
	unsigned int m_flags; // 0x00
	sName24 m_name;       // 0x04
	sName24 m_parentName; // 0x1c
	sVec3 m_pos;          // 0x34
	float m_radius;       // 0x40
};

// Description of a cKillBox.
struct sKillBoxDesc {
	unsigned int m_flags; // 0x00
	sName24 m_name;       // 0x04
	sName24 m_parentName; // 0x1c
	sVec3 m_pos;          // 0x34
	sVec3 m_size;         // 0x40 full extents
};

// Spherical kill volume. Registers with the supervisor unless the object is flagged 0x800000.
// SIZE 0x70
// VTABLE: LEGORACERS2 0x535ea8
class cKillSphere : public cObject {
public:
	cKillSphere(sKillSphereDesc* p_desc)
		: cObject(9, (sObjectDesc*) p_desc, 0), m_pos(p_desc->m_pos), m_radius(p_desc->m_radius),
		  m_radiusSq(p_desc->m_radius * p_desc->m_radius), m_group((unsigned char) (p_desc->m_flags >> 5))
	{
	}

	virtual int VTable0x50() { return sizeof(*this); } // 0x45fa20 (shared)

	void FUN_004a2f10();      // register with the supervisor
	void FUN_004a2fe0();      // unregister
	int VTable0x18(float p_time); // development builds: draw the sphere

	sVec3 m_pos;            // 0x58
	float m_radius;         // 0x64
	float m_radiusSq;       // 0x68
	unsigned char m_group;  // 0x6c
};

// Box-shaped kill volume (axis aligned). In development builds it builds a mesh of the box corners.
// SIZE 0x84
// VTABLE: LEGORACERS2 0x535f0c
class cKillBox : public cObject {
public:
	cKillBox(sKillBoxDesc* p_desc)
		: cObject(9, (sObjectDesc*) p_desc, 0), m_pos(p_desc->m_pos), m_size(p_desc->m_size), m_verts(0)
	{
		m_group = (unsigned char) (p_desc->m_flags >> 5);
	}

	// FUNCTION: LEGORACERS2 0x4b6f30
	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_004a2f10();      // register with the supervisor, or build the corner mesh
	void FUN_004a2fe0();      // unregister / free the mesh
	int VTable0x18(float p_time); // development builds: draw the box

	int FUN_004b53a0(float* p_pos); // 1 if the point is inside the box

	sVec3 m_pos;            // 0x58 centre
	sVec3 m_size;           // 0x64 full extents
	sVec3 m_halfSize;       // 0x70 half extents (set by FUN_004a2f10)
	unsigned char m_group;  // 0x7c
	float* m_verts;         // 0x80 8 corners (24 floats), development builds only
};

// Holds the kill volumes (64 of each). Found by name ("KillSphereSupervisor") by the volumes.
// SIZE 0x258
// VTABLE: LEGORACERS2 0x535d18
class cKillSphereSupervisor : public cObject {
public:
	cKillSphereSupervisor(sObjectDesc* p_desc);

	int VTable0x14() { return 0; } // 0x403910
	virtual int VTable0x50() { return sizeof(*this); } // 0x48e510 (shared)

	void FUN_004a2f10();      // clear the lists
	void FUN_004a2fe0();      // shut down every volume

	void FUN_004b5510(cKillSphere* p_sphere);  // add
	void FUN_004b5540(cKillBox* p_box);        // add
	void FUN_004b5570(cKillSphere* p_sphere);  // remove
	void FUN_004b5590(cKillBox* p_box);        // remove
	int FUN_004b55c0(float* p_pos);            // 1 if the point is inside a sphere or a box

	cKillSphere* m_spheres[64]; // 0x58
	cKillBox* m_boxes[64];      // 0x158
};

// VTABLE: LEGORACERS2 0x535e98
class cKillSphereFactory : public cObjectFactory {
public:
	cKillSphereFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// VTABLE: LEGORACERS2 0x535efc
class cKillBoxFactory : public cObjectFactory {
public:
	cKillBoxFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// VTABLE: LEGORACERS2 0x535f60
class cKillSphereSupervisorFactory : public cObjectFactory {
public:
	cKillSphereSupervisorFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// ---------------------------------------------------------------------------
// AI track
// ---------------------------------------------------------------------------

// One quad of a section's centre line, 0x24 bytes (9 floats).
struct sAIQuadRec {
	sVec3 m_pos;       // 0x00 centre of the quad
	sVec3 m_dir;       // 0x0c direction along the track
	float m_width0;    // 0x18
	float m_width1;    // 0x1c
	float m_unk0x20;   // 0x20
};

// Description of a cAISection (common head, then these from 0x34).
struct sAISectionDesc {
	unsigned int m_flags; // 0x00
	sName24 m_name;       // 0x04
	sName24 m_parentName; // 0x1c
	int m_index;          // 0x34 1-based index in the supervisor
	int m_next[8];        // 0x38 successor section indices (0 = unused)
	int m_prev[8];        // 0x58 predecessor section indices
	short m_unk0x78;      // 0x78
	short m_unk0x7a;      // 0x7a
	int m_unk0x7c;        // 0x7c
	sAIQuadRec m_quads[8]; // 0x80
};

// Description of a cAIQuad.
struct sAIQuadDesc {
	unsigned int m_flags; // 0x00
	sName24 m_name;       // 0x04
	sName24 m_parentName; // 0x1c
	sVec3 m_corners[4];   // 0x34
	sVec3 m_unk0x64;      // 0x64
	char m_unk0x70[0x96 - 0x70]; // 0x70
	short m_unk0x96;      // 0x96 changed from 1 to 100 by cAIQuad::FUN_004a2f10
};

// A stretch of the AI track. Registers with the supervisor (the parent) in release builds.
// SIZE 0x1c8
// VTABLE: LEGORACERS2 0x535d6c
class cAISection : public cObject {
public:
	cAISection(sObjectDesc* p_desc); // 0x4b5680

	// FUNCTION: LEGORACERS2 0x4b56d0
	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_004a2f10();      // copy the description, register with the supervisor

	cAISupervisor* m_supervisor; // 0x58
	int m_index;                 // 0x5c 1-based
	int m_next[8];               // 0x60 successor indices (compact: unused entries are 0)
	int m_prev[8];               // 0x80 predecessor indices
	short m_unk0xa0;             // 0xa0 nonzero: section has special handling
	short m_unk0xa2;             // 0xa2
	int m_unk0xa4;               // 0xa4
	sAIQuadRec m_quads[8];       // 0xa8
};

// Debug quad of the AI track: four corners drawn as a double-sided textured model.
// SIZE 0xc0
// VTABLE: LEGORACERS2 0x535dc0
class cAIQuad : public cObject {
public:
	cAIQuad(sObjectDesc* p_desc); // 0x4b57f0
	virtual ~cAIQuad();           // 0x4b5a50 (deleting destructor 0x4b5860)

	// FUNCTION: LEGORACERS2 0x4b5850
	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_004a2f10();      // development builds: build the model
	void FUN_004a2fe0();      // development builds: release it
	void FUN_004b5a60();      // build the quad model (cModel with one mesh of 4 vertices, 4 triangles)

	cModel* m_model;          // 0x58
	sVec3 m_corners[4];       // 0x5c
	sVec3 m_unk0x8c;          // 0x8c copied from the description at 0x64
	char m_unk0x98[0x28];     // 0x98 not used by this unit
};

// Material description passed to the renderer's FUN_004be050 (0x1c bytes): a view of sMaterialParams
// (model.h, field names from m1).
struct sRendererMaterialDesc {
	int m_blend;        // 0x00
	sColour m_diffuse;  // 0x04
	sColour m_ambient;  // 0x08
	sColour m_specular; // 0x0c
	float m_emissive;   // 0x10
	float m_power;      // 0x14
	int m_opacity;      // 0x18 (float in sMaterialParams; 0 here)
};

// One object near an AI car, see sAIAgent::FUN_004b6fa0.
// The class of those objects (0x453330 unit) is not decompiled; sAIAgent is the part this unit uses.
struct sAINear {
	float m_dist;       // 0x00 distance to the car
	float m_dot;        // 0x04 cosine of the angle to the car's forward vector
	cUnk0x54* m_body;   // 0x08 the other object's body
};

// The AI controller object created by cAISupervisor::FUN_004b60d0 (a cObject; its first 0x58 bytes
// are the cObject part). Not a real class: a view for the functions of this unit that take it as
// `this` (0x4b6fa0, 0x4b7250).
struct sAIAgent {
	void FUN_004b6fa0();                                    // collect the objects near the car
	float FUN_004b7250(sVec3* p_target, float p_radius);    // lateral distance / width

	char m_cObject[0x58];       // 0x00
	cGeneralMobile* m_car;      // 0x58 the controlled car
	int m_unk0x5c;              // 0x5c
	cAISupervisor* m_supervisor; // 0x60
	int m_unk0x64;              // 0x64 (the last argument of FUN_004b60d0)
	cAISection* m_section;      // 0x68 the section the agent is in (target of FUN_004b6450's route search)
	int m_unk0x6c;              // 0x6c
	float m_radiusSq;           // 0x70 squared search radius of FUN_004b6fa0
	sAINear m_near[32];         // 0x74
	int m_nearCount;            // 0x1f4
};

// The AI track. Sections are 1-based: m_sections[i - 1] is section i; m_count is the number of
// sections. Section / quad positions are passed around as a (cAISection*, int quad) pair, always by
// pointer so that the search functions can update them in place.
// SIZE 0x90c
// VTABLE: LEGORACERS2 0x535e14
class cAISupervisor : public cObject {
public:
	cAISupervisor(sObjectDesc* p_desc); // 0x4b5ff0

	int VTable0x14() { return 0; } // 0x403910
	int VTable0x18(float p_time) { return 0; } // 0x4047a0

	// FUNCTION: LEGORACERS2 0x4b6050
	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_004a2f10();                                       // 0x4b6060: copy the description, clear the tables
	void FUN_004b60c0(cAISection* p_section);                  // register a section
	cObject* FUN_004b60d0(int p_car, sName24 p_className, int p_extra); // create an AI agent for a car
	void FUN_004b61b0(int p_car, int p_newCar);                // retarget an agent and clear its list
	sAIAgent* FUN_004b61f0(int p_car);                         // find the agent of a car

	// Advance the (section, quad) pair p_section / p_quad along the track (forwards when p_forward is
	// set) while the position is past the quad: at most 100 steps.
	void FUN_004b6230(cAISection** p_section, int* p_quad, float* p_pos, float* p_dir, int p_forward, int p_a6, int p_a7);
	// Step to the next / previous section when the quad index overflows: picks the successor whose
	// quad faces p_dir best (p_agent != 0: the one with the shortest route to the agent's section).
	void FUN_004b6450(cAISection** p_section, float* p_pos, float* p_dir, int p_forward, int p_flag, int p_agent);
	int FUN_004b66f0(cAISection* p_from, cAISection* p_to, int p_dist, int p_depth); // route length in sections
	// Average direction of the next four quads; written to p_out (x and z negated when not forward).
	void FUN_004b67f0(cAISection** p_section, int* p_quad, float* p_pos, int p_forward, float* p_out, int p_a6, sVec3 p_dir);
	// Nearest quad to p_pos over all sections (starts from the current pair).
	void FUN_004b6930(cAISection** p_section, int* p_quad, float* p_pos);
	int FUN_004b6a60(cAISection* p_a, int p_quadA, cAISection* p_b, int p_quadB, int p_unused, int p_flag);
	// Classify p_dir against the p_pos direction rotated 45 degrees either way about p_axis: a region
	// number 0 - 4. The original is a thiscall that does not use `this` (it is stdcall-like: ret 0xc),
	// so it is declared here although the supervisor is not involved.
	int FUN_004b73d0(sVec3* p_pos, sVec3* p_dir, sVec3* p_axis);
	int FUN_004b6b30(cAISection* p_from, cAISection* p_to, int p_depth); // steps forwards from p_from to p_to, 9 = not found
	int FUN_004b6bc0(cAISection* p_from, cAISection* p_to, int p_depth); // steps backwards

	int m_count;                      // 0x58 number of sections
	cAISection* m_sections[256];      // 0x5c
	int m_unk0x45c;                   // 0x45c
	int m_unk0x460;                   // 0x460
	char m_unk0x464[0x400];           // 0x464
	int m_unk0x864;                   // 0x864
	float m_scratch[8];               // 0x868 FUN_004b6450's per-neighbour scores
	int m_agentCount;                 // 0x888
	sAIAgent* m_agents[32];           // 0x88c
};

// VTABLE: LEGORACERS2 0x535e68
class cAISupervisorFactory : public cObjectFactory {
public:
	cAISupervisorFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
	int VTable0x08() { return 3; } // 0x4ba110 (shared)
	int VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize); // "AI Supervisor Layer %i"
};

// VTABLE: LEGORACERS2 0x535e78
class cAISectionFactory : public cObjectFactory {
public:
	cAISectionFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// VTABLE: LEGORACERS2 0x535e88
class cAIQuadFactory : public cObjectFactory {
public:
	cAIQuadFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // AITRACK_H
