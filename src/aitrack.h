#ifndef AITRACK_H
#define AITRACK_H

#include "generalmobile.h"

#include "objectfactory.h"
#include "maths.h"
#include "visualise.h"

#include <stdio.h>
#include "globalvecs.h"

class cModel;

// Unit 0x4b4ef0 - 0x4b7530: the AI track description and the kill volumes.
//
// AI track: cAISupervisor (one per track, parent of the sections), cAISection (a stretch of track
// with up to 8 predecessors / successors and 8 quads describing its centre line) and cAIQuad (a
// debug quad, drawn as a textured model in development builds). Racing AI controllers (the
// 0x453330 unit) find where they are on the track with the helper functions of cAISupervisor
// (0x4b6230 - 0x4b6bc0), which take section pointers and quad indices by reference.
//
// Kill volumes: cKillSphere and cKillBox register with cKillSphereSupervisor (looked up by the name
// "KillSphereSupervisor"); TestPosition asks whether a point is inside any of them.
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

// Description of a cAISupervisor (the common head, then four counts).
struct sAISupervisorDesc {
	cObjectControl m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
	int m_unk0x34;         // 0x34
	int m_unk0x38;         // 0x38
	int m_unk0x3c;         // 0x3c
	int m_count;           // 0x40
};

// Description of a cKillSphere (the common head, then the sphere at 0x34).
struct sKillSphereDesc : public sInitCObject { // 0x00 head (flags, names) = PS2 sInitCObject
	Vector m_pos;          // 0x34
	float m_radius;       // 0x40
};

// Description of a cKillBox.
struct sKillBoxDesc : public sInitCObject { // 0x00 head (flags, names) = PS2 sInitCObject
	Vector m_pos;          // 0x34
	Vector m_size;         // 0x40 full extents
};

// Spherical kill volume. Registers with the supervisor unless the object is flagged 0x800000.
// SIZE 0x70
// VTABLE: LEGORACERS2 0x535ea8
class cKillSphere : public cObject {
public:
	cKillSphere(sKillSphereDesc* p_desc)
		: cObject(tGeneral, p_desc, 0)
	{
		m_pos = p_desc->m_pos;
		float r = p_desc->m_radius;
		m_radius = r;
		m_radiusSq = r * r;
		m_group = p_desc->m_flags.LayerNumber;
	}

	// FUNCTION: LEGORACERS2 0x45fa20 FOLDED
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50: 0x45fa20 (shared)

	void InitialiseObject();      // register with the supervisor
	void ShutDownObject();      // unregister
	int UpdateObject(float p_time); // VTable0x18: development builds: draw the sphere

	Vector m_pos;            // 0x58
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
		: cObject(tGeneral, p_desc, 0), m_verts(0)
	{
		m_pos = p_desc->m_pos;
		m_size = p_desc->m_size;
		m_group = p_desc->m_flags.LayerNumber;
	}

	// FUNCTION: LEGORACERS2 0x4b6f30
	virtual int GetObjectSize() { return sizeof(*this); }

	void InitialiseObject();      // register with the supervisor, or build the corner mesh
	void ShutDownObject();      // unregister / free the mesh
	int UpdateObject(float p_time); // VTable0x18: development builds: draw the box

	int PointInBox(const Vector& p_pos); // 1 if the point is inside the box

	Vector m_pos;            // 0x58 centre
	Vector m_size;           // 0x64 full extents
	Vector m_halfSize;       // 0x70 half extents (set by InitialiseObject)
	unsigned char m_group;  // 0x7c
	Vector* m_verts;        // 0x80 8 corners, development builds only
};

// Holds the kill volumes (64 of each). Found by name ("KillSphereSupervisor") by the volumes.
// SIZE 0x258
// VTABLE: LEGORACERS2 0x535d18
class cKillSphereSupervisor : public cObject {
public:
	cKillSphereSupervisor(sInitCObject& p_desc);

	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14: 0x403910
	// FUNCTION: LEGORACERS2 0x48e510 FOLDED
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50: 0x48e510 (shared)

	void InitialiseObject();      // clear the lists
	void ShutDownObject();      // shut down every volume

	void AddSphere(cKillSphere* p_sphere);  // add
	void AddBox(cKillBox* p_box);        // add
	void RemoveSphere(cKillSphere* p_sphere);  // remove
	void RemoveBox(cKillBox* p_box);        // remove
	int TestPosition(const Vector& p_pos);            // 1 if the point is inside a sphere or a box

	cKillSphere* m_spheres[64]; // 0x58
	cKillBox* m_boxes[64];      // 0x158
};

// VTABLE: LEGORACERS2 0x535e98
class cRegisterKillSphere : public cObjectFactory {
public:
	cRegisterKillSphere(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4b6df0
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sObjectDesc*) p_desc)->m_flags.SetUpdateSleep(1);

		return new cKillSphere((sKillSphereDesc*) p_desc);
	}
};

// VTABLE: LEGORACERS2 0x535efc
class cRegisterKillBox : public cObjectFactory {
public:
	cRegisterKillBox(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4b6ea0
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sObjectDesc*) p_desc)->m_flags.SetUpdateSleep(1);

		return new cKillBox((sKillBoxDesc*) p_desc);
	}
};

// VTABLE: LEGORACERS2 0x535f60
class cRegisterKillSphereSupervisor : public cObjectFactory {
public:
	cRegisterKillSphereSupervisor(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4b6f70
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		return new cKillSphereSupervisor(*(sInitCObject*) p_desc);
	}
};

// ---------------------------------------------------------------------------
// AI track
// ---------------------------------------------------------------------------

// One quad of a section's centre line, 0x24 bytes (9 floats).
struct sAIQuadRec {
	Vector m_pos;       // 0x00 centre of the quad
	Vector m_dir;       // 0x0c direction along the track
	float m_width0;    // 0x18
	float m_width1;    // 0x1c
	unsigned short m_slowDown; // 0x20 nonzero: lowers the AI speed limits in this quad (UNSURE-NAME)
	unsigned short m_unk0x22;  // 0x22
};

// Description of a cAISection (common head, then these from 0x34).
struct sAISectionDesc {
	cObjectControl m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
	int m_index;          // 0x34 1-based index in the supervisor
	int m_next[8];        // 0x38 successor section indices (0 = unused)
	int m_prev[8];        // 0x58 predecessor section indices
	short m_shortcut;     // 0x78 (cAISection::m_shortcut)
	short m_unk0x7a;      // 0x7a
	float m_speedLimit;   // 0x7c (cAISection::m_speedLimit)
	sAIQuadRec m_quads[8]; // 0x80
};

// Description of a cAIQuad.
struct sAIQuadDesc {
	cObjectControl m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
	Vector m_corners[4];   // 0x34
	Vector m_unk0x64;      // 0x64
	char m_unk0x70[0x96 - 0x70]; // 0x70
	short m_unk0x96;      // 0x96 changed from 1 to 100 by cAIQuad::InitialiseObject
};

// A stretch of the AI track. Registers with the supervisor (the parent) in release builds.
// SIZE 0x1c8
// VTABLE: LEGORACERS2 0x535d6c
class cAISection : public cObject {
public:
	cAISection(sObjectDesc* p_desc); // 0x4b5680

	// FUNCTION: LEGORACERS2 0x4b56d0
	virtual int GetObjectSize() { return sizeof(*this); }

	void InitialiseObject();      // copy the description, register with the supervisor

	cAISupervisor* m_supervisor; // 0x58
	int m_index;                 // 0x5c 1-based
	int m_next[8];               // 0x60 successor indices (compact: unused entries are 0)
	int m_prev[8];               // 0x80 predecessor indices
	short m_shortcut;            // 0xa0 nonzero: branch taken only by agents that ask for it, else avoided. UNSURE-NAME
	short m_unk0xa2;             // 0xa2
	float m_speedLimit;          // 0xa4 speed limit of the section (cCarAIObject). UNSURE-NAME
	sAIQuadRec m_quads[8];       // 0xa8
};

// A cAIQuad corner: an Vector whose default constructor copies the default offset g_defaultPosition (globalvecs.cpp).
// The original builds m_corners with the member-array construction loop BEFORE the vptr store.
struct sAIQuadCorner : public Vector {
	sAIQuadCorner() { *(Vector*) this = g_defaultPosition; }
};

// Debug quad of the AI track: four corners drawn as a double-sided textured model.
// SIZE 0xc0
// VTABLE: LEGORACERS2 0x535dc0
class cAIQuad : public cObject {
public:
	static short BitMapNum; // PS2 cAIQuad::BitMapNum (0x679c44)
	static short MaterialIndex; // PS2 cAIQuad::MaterialIndex (0x679bc4)
	cAIQuad(sObjectDesc* p_desc); // 0x4b57f0
	virtual ~cAIQuad();           // 0x4b5a50 (deleting destructor 0x4b5860)

	// FUNCTION: LEGORACERS2 0x4b5850
	virtual int GetObjectSize() { return sizeof(*this); }

	void InitialiseObject();      // development builds: build the model
	void ShutDownObject();      // development builds: release it
	void MakeModel();      // build the quad model (cModel with one mesh of 4 vertices, 4 triangles)

	cModel* m_model;          // 0x58
	sAIQuadCorner m_corners[4]; // 0x5c each starts as g_defaultPosition (member-array construction loop)
	Vector m_unk0x8c;          // 0x8c copied from the description at 0x64
	char m_unk0x98[0x28];     // 0x98 not used by this unit
};

// Material description passed to the renderer's LoadMaterial (0x1c bytes): a view of sMaterialParams
// (model.h, field names from m1).
struct sRendererMaterialDesc {
	int m_blend;        // 0x00
	cRGBA m_diffuse;  // 0x04
	cRGBA m_ambient;  // 0x08
	cRGBA m_specular; // 0x0c
	float m_emissive;   // 0x10
	float m_power;      // 0x14
	float m_opacity;    // 0x18
};

// The AI driver objects (cAIObject, aicontroller.h, and its subclasses) are what the supervisor calls agents.
class cAIObject;

// The AI track. Sections are 1-based: m_sections[i - 1] is section i; m_count is the number of
// sections. Section / quad positions are passed around as a (cAISection*, int quad) pair, always by
// pointer so that the search functions can update them in place.
// SIZE 0x90c
// VTABLE: LEGORACERS2 0x535e14
class cAISupervisor : public cObject {
public:
	void SetAIObjectSleeping(cGeneralMobile* p_object, int p_sleeping); // empty on PC (0x489970)
	cAISupervisor(sObjectDesc* p_desc); // 0x4b5ff0

	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14: 0x403910
	virtual int UpdateObject(float p_time); // out of line (PS2)

	// FUNCTION: LEGORACERS2 0x4b6050
	virtual int GetObjectSize() { return sizeof(*this); }

	void InitialiseObject();                                       // 0x4b6060: copy the description, clear the tables
	void RegisterAISection(cAISection* p_section);                  // register a section
	cObject* RegisterObject(cGeneralMobile* p_car, String24 p_className, int p_extra); // create an AI agent for a car
	void ChangeRegisteredObject(cGeneralMobile* p_car, cGeneralMobile* p_newCar);                // retarget an agent and clear its list
	cAIObject* GetAIObject(cGeneralMobile* p_car);                         // find the agent of a car

	// Advance the (section, quad) pair p_section / p_quad along the track (forwards when p_forward is
	// set) while the position is past the quad: at most 100 steps.
	void FindNextPoint(cAISection** p_section, int* p_quad, const Vector& p_pos, Vector& p_dir, int p_forward, int p_a6, cGeneralMobile* p_a7);
	// Step to the next / previous section when the quad index overflows: picks the successor whose
	// quad faces p_dir best (p_agent != 0: the one with the shortest route to the agent's section).
	void AdvanceSection(cAISection*& p_section, const Vector& p_pos, Vector& p_dir, int p_forward, int p_flag, cGeneralMobile* p_agent);
	int RecurseDistToSection(cAISection* p_from, cAISection* p_to, int p_dist, int p_depth); // route length in sections
	// Average direction of the next four quads; written to p_out (x and z negated when not forward).
	void GetAverageCurve(cAISection** p_section, int* p_quad, const Vector& p_pos, int p_forward, Vector& p_out, int p_a6, Vector p_dir);
	// Nearest quad to p_pos over all sections (starts from the current pair).
	void FindWhereIAm(cAISection** p_section, int* p_quad, const Vector& p_pos);
	int IsPointInFront(cAISection* p_a, int p_quadA, cAISection* p_b, int p_quadB, int p_unused, int p_flag);
	// Classify p_dir against the p_pos direction rotated 45 degrees either way about p_axis: a region
	// number 0 - 4. The original is a thiscall that does not use `this` (it is stdcall-like: ret 0xc),
	// so it is declared here although the supervisor is not involved.
	// 0x4b73d0 is cAIController::FindQuadrant (aicontroller.h).
	int RecurseIPIFForward(cAISection* p_from, cAISection* p_to, int p_depth); // steps forwards from p_from to p_to, 9 = not found
	int RecurseIPIFBackward(cAISection* p_from, cAISection* p_to, int p_depth); // steps backwards

	int m_count;                      // 0x58 number of sections
	cAISection* m_sections[256];      // 0x5c
	int m_unk0x45c;                   // 0x45c
	int m_unk0x460;                   // 0x460
	char m_unk0x464[0x400];           // 0x464
	int m_unk0x864;                   // 0x864
	float m_scratch[8];               // 0x868 AdvanceSection's per-neighbour scores
	int m_agentCount;                 // 0x888
	cAIObject* m_agents[32];           // 0x88c
	void ResetObject(cGeneralMobile* p_object); // PS2, unreferenced (no PC code) (hdr28)
};

// VTABLE: LEGORACERS2 0x535e68
class cRegisterAISupervisor : public cObjectFactory {
public:
	cRegisterAISupervisor(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4b6c80
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		return new cAISupervisor((sObjectDesc*) p_desc);
	}
	// FUNCTION: LEGORACERS2 0x4ba110 FOLDED
	int GetVersionNum() { return 3; } // 0x4ba110 (shared)
	// FUNCTION: LEGORACERS2 0x4b6cb0
	int ConvertInitDataToNewFormat(void* p_buffer, unsigned int& p_size, int p_c, unsigned int p_bufferSize) // "AI Supervisor Layer %i"
	{
		if (p_c < 2) {
			sObjectDesc* desc = (sObjectDesc*) p_buffer;
			sprintf(desc->m_name.m_name, "AI Supervisor Layer %i", desc->m_flags.LayerNumber);
			return 1;
		}

		return 0;
	}
};

// VTABLE: LEGORACERS2 0x535e78
class cRegisterAISection : public cObjectFactory {
public:
	cRegisterAISection(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4b6d20
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sObjectDesc*) p_desc)->m_flags.SetUpdateSleep(1);

		return new cAISection((sObjectDesc*) p_desc);
	}
};

// VTABLE: LEGORACERS2 0x535e88
class cRegisterAIQuad : public cObjectFactory {
public:
	cRegisterAIQuad(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4b6d90
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		return new cAIQuad((sObjectDesc*) p_desc);
	}
};

extern cRegisterKillSphere g_killSphereFactory;
extern cRegisterKillBox g_killBoxFactory;
extern cRegisterKillSphereSupervisor g_killSphereSupervisorFactory;
extern cRegisterAISection g_aiSectionFactory;
extern cRegisterAISupervisor g_aiSupervisorFactory;

#endif // AITRACK_H
