#ifndef COLLISION_H
#define COLLISION_H

#include "collisionworld.h"

class cUnk0x54;

// ---------------------------------------------------------------------------
// Placeholders for classes decompiled elsewhere (bodies in the stubs copy)
// ---------------------------------------------------------------------------

// 0x98-byte collision body of an object (0x4d7890 - 0x4d87e0). Created by
// cUnk0x535fa0::FUN_004f4cf0 for cObject::FUN_004a2f10 and kept in cUnk0x54::m_unk0x08.
class cUnk0x4d7eb0 {
public:
	cUnk0x4d7eb0(int p_model, cUnk0x54* p_owner); // 0x4d7eb0
	~cUnk0x4d7eb0();                              // 0x4d7fa0

	void FUN_004d7ff0(int p_a, int p_b, int* p_c);
	void FUN_004d8110();
	void FUN_004d8150();
	void FUN_004d8300(int p_a, int p_b, int p_c);
	void FUN_004d8460(sVec3* p_a, sVec3* p_b, float p_c);

	int m_unk0x00[0x26]; // 0x00
};

// Data handed to the list walk in cUnk0x535fa0::VTable0x18.
struct sUnk0x4f4c50 {
	cUnk0x4d7eb0* m_body; // 0x00
};

// 0x3c-byte box description (0x5052e0 - 0x5072f0).
class cUnk0x505300 {
public:
	cUnk0x505300(); // 0x505300

	void FUN_00506e60(int p_a, int p_b, int p_c, int p_d);

	int m_unk0x00[15]; // 0x00
};

class cUnk0x4fa8f0;

// 0x50-byte builder that writes a terrain or a bounding box shell into a buffer.
class cUnk0x4d7bc0 {
public:
	cUnk0x4d7bc0(int p_source);           // 0x4d7be0 (terrain)
	cUnk0x4d7bc0(cUnk0x505300* p_box);    // 0x4d78b0 (bounding box shell)
	~cUnk0x4d7bc0();                      // 0x4d7bc0

	void FUN_004fab00(cUnk0x4fa8f0* p_buffer, int* p_offset, int p_size);

	int m_unk0x00[0x14]; // 0x00
};

// The built buffer (terrain: 0x1894 bytes, bounding box shell: 0x8c bytes).
class cUnk0x4fa8f0 {
public:
	int FUN_004fa8f0(cUnk0x4fa8f0* p_base); // fix up after building?
	void FUN_004d7910(cUnk0x505300* p_box); // update a shell in place
};

// Object whose position (at 0x04) is moved by cUnk0x535fa0::VTable0x1c.
struct sUnk0x4f4eb0 {
	int m_unk0x00; // 0x00
	sVec3 m_pos;   // 0x04
};

// ---------------------------------------------------------------------------
// The collision interface. One 8-byte instance, created by 0x4b95e0 and kept in g_unk0x679e34
// (objectlist.cpp's g_unk0x679e34->VTable0x18() is slot 6 here). The wrappers at 0x4b97f0 -
// 0x4b98d0 (unk679e34.cpp) call the non-virtual methods.
// ---------------------------------------------------------------------------

// VTABLE: LEGORACERS2 0x535fc0
// SIZE 0x08
class cUnk0x535fc0 {
public:
	virtual ~cUnk0x535fc0() {} // 0x4b96d0 (scalar deleting destructor)
	virtual int VTable0x04(sUnk0x679e30** p_out) = 0;
	virtual int VTable0x08(sVec3* p_centre, float p_radius, int p_a) = 0;
	virtual int VTable0x0c(sVec3* p_start, sVec3* p_end, sUnk0x4f53e0* p_result) = 0;
	virtual void VTable0x10(cUnk0x4d7eb0* p_body, int p_a, int p_b, int p_c) = 0;
	virtual void VTable0x14(cUnk0x4d7eb0* p_body, int p_a, int p_b, int p_c) = 0;
	virtual void VTable0x18() = 0;
	virtual float VTable0x1c(sUnk0x4f4eb0* p_object, sVec3* p_dir, float p_epsilon) = 0;

	int m_unk0x04; // 0x04
};

// VTABLE: LEGORACERS2 0x535fa0
// SIZE 0x08
class cUnk0x535fa0 : public cUnk0x535fc0 {
public:
	int VTable0x04(sUnk0x679e30** p_out);
	int VTable0x08(sVec3* p_centre, float p_radius, int p_a);
	int VTable0x0c(sVec3* p_start, sVec3* p_end, sUnk0x4f53e0* p_result);
	void VTable0x10(cUnk0x4d7eb0* p_body, int p_a, int p_b, int p_c);
	void VTable0x14(cUnk0x4d7eb0* p_body, int p_a, int p_b, int p_c);
	void VTable0x18();
	float VTable0x1c(sUnk0x4f4eb0* p_object, sVec3* p_dir, float p_epsilon);

	cUnk0x4fa8f0* FUN_004f4cc0(cUnk0x4fa8f0* p_buffer);
	cUnk0x4d7eb0* FUN_004f4cf0(int p_model, cUnk0x54* p_owner);
	cUnk0x4fa8f0* FUN_004f4d30(int p_source);                // "Creating a new terrain."
	int FUN_004f4dc0(cUnk0x4d7eb0** p_body);                  // delete
	void FUN_004f4df0(cUnk0x4d7eb0* p_body);
	void FUN_004f4e00(cUnk0x4d7eb0* p_body);
	int FUN_004f4e10(cUnk0x4fa8f0** p_buffer);                // free
	void FUN_004f4ff0(cUnk0x4fa8f0** p_shell, int p_a, int p_b, int p_c, int p_d); // "Creating a new Bounding box shell."

	int FUN_004047a0(sUnk0x4f4eb0* p_object); // shared "return 0" function in the game code
};

#endif // COLLISION_H
