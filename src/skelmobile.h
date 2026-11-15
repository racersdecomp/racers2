#ifndef SKELMOBILE_H
#define SKELMOBILE_H

#include "bonusai.h"
#include "objectlist.h"
#include "hullmodel.h"
#include "mobilebody.h"

// Unit 0x452360 - 0x453320: a subclass of cSkeleton (constructor 0x4c1ee0, size 0x2a4; g27's
// skeleton.h) that adds 0xf8 bytes. The class name is a guess (it is probably a rolling /
// bouncing character; the object name global is "noname").
//
// Like cGeneralMobile (generalmobile.h) it has two vtables: 0x531e78 at +0 (cObject) and 0x531e28
// at +0x58 (a cMobileBody subclass). The provisional base classes below stand in for cSkeleton,
// cUnk0x5308d0, cGeneralMobile and cMobileBody of g17/g27's headers; the integrator should replace
// them with those (same layout, same virtual slots) and drop skelmobile_stubs.cpp.

// Objects at 0x30c (slot 0x34 takes nothing).
class cSkelUnk30c {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
};

// Contact record handed to slot 13 of the body vtable.
struct sSkelContactBody {
	int m_unk0x00;
	cObject* m_owner; // 0x04
};

// SIZE 0x30
struct sSkelContact {
	char m_unk0x00[0x0c];
	sVec3 m_pos;               // 0x0c
	char m_unk0x18[0x28 - 0x18];
	sSkelContactBody* m_a;     // 0x28
	sSkelContactBody* m_b;     // 0x2c
};

// What FUN_004a6440 returns (copied into the owner at 0xe4 as five dwords).
struct sSkelRecord {
	int m_unk0x00[4];
	short m_type; // 0x10
	short m_unk0x12;
};

class cSkelUnk54 {
public:
	sSkelRecord* FUN_004a6440();
};

// The object the global at 0x53e3c0+0x48 points to (a cObject with a body at +0x58).
class cSkelPlayerBody {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c(void* p_a, sVec3* p_b, float p_c);
};

// The object the global at 0x53e3c0+0x48 points to (a cObject with a body at +0x58).
class cSkelPlayer : public cObject {
public:
	// 0x4c4200 (hullmodel.h sUnk0x4faef0Owner)
	void FUN_004c4200(sVec3* p_a, sVec3* p_b, sVec3* p_c) { ((sUnk0x4faef0Owner*) this)->FUN_004c4200(p_a, p_b, p_c); }

	cSkelPlayerBody m_body; // 0x58
};

// Something with flags at +0xd8 and a float at +0xfc (the object at 0x2a4).
class cSkelOwner {
public:
	char m_unk0x00[0xd8];
	unsigned char m_flags; // 0xd8 bit 2: attached
	char m_unk0xd9[0xe4 - 0xd9];
	int m_record[5];       // 0xe4
	char m_unk0xf8[0xfc - 0xf8];
	float m_mass;          // 0xfc
};

// Entry of the object at +0x1e4 (+0x90 + 4 * index).
struct sSkelTrack {
	int m_unk0x00;
	struct sSkelTrackInfo* m_info; // 0x04
	char m_unk0x08[0x14 - 0x08];
	float m_time;                  // 0x14
};

struct sSkelTrackInfo {
	char m_unk0x00[0x138];
	float m_rate; // 0x138
};

class cSkelTracks {
public:
	char m_unk0x00[0x90];
	sSkelTrack* m_tracks[1]; // 0x90
};

// Provisional cMobileBody at +0x58. SIZE 0x128
class cSkelBodyBase {
public:
	virtual void Body0x00() {}
	virtual void Body0x04() {}
	virtual int Body0x08() { return 1; }
	virtual void Body0x0c() {}
	virtual void Body0x10(int) {}
	virtual sVec3* Body0x14() { return 0; }
	virtual sQuat* Body0x18() { return 0; }
	virtual sQuat* Body0x1c() { return 0; } // rotation
	virtual void Body0x20() {}
	virtual void Body0x24(const sQuat* p_rot) {} // set the rotation
	virtual void Body0x28() {}
	virtual void Body0x2c() {}
	virtual void Body0x30() {}
	virtual int Body0x34(sSkelContact* p_contact) { return 0; }
	virtual void Body0x38(int) {}
	virtual void Body0x3c(int, int) {}
	virtual void Body0x40() {}
	virtual void Body0x44() {}
	virtual void Body0x48() {}
	virtual void Body0x4c() {}

	// 0x4a6620 / 0x4a67b0 (mobilebody.h cMobileBody)
	int FUN_004a6620() { return ((cMobileBody*) this)->FUN_004a6620(); }
	int FUN_004a67b0() { return ((cMobileBody*) this)->FUN_004a67b0(); }

	char m_unk0x04[0x100 - 0x5c];
	sVec3 m_unk0x100;          // 0x100
	sVec3 m_unk0x10c;          // 0x10c
	sVec3 m_unk0x118;          // 0x118
	sVec3 m_unk0x124;          // 0x124
	char m_unk0x130[0x154 - 0x130];
	sVec3 m_unk0x154;          // 0x154
	sVec3 m_unk0x160;          // 0x160
	char m_unk0x16c[0x178 - 0x16c];
	float m_unk0x178;          // 0x178
	char m_unk0x17c[4];        // 0x17c
};

// Provisional cSkeleton, 0x180 - 0x2a4. Its constructor is out of line at 0x4c1ee0.
class cSkelBase : public cObject, public cSkelBodyBase {
public:
	cSkelBase(void* p_desc);

	// 0x4c24b0 (skeleton.h cSkeleton)
	void FUN_004c24b0(const sVec3* p_vec);

	char m_unk0x180[0x18c - 0x180];
	unsigned int m_unk0x18c;       // 0x18c flags
	char m_unk0x190[0x1e4 - 0x190];
	cSkelTracks* m_unk0x1e4;       // 0x1e4
	char m_unk0x1e8[0x288 - 0x1e8];
	sVec3 m_unk0x288;              // 0x288
	char m_unk0x294[0x2a4 - 0x294];
};

// SIZE 0x39c
// VTABLE: LEGORACERS2 0x531e78 cObject
// VTABLE: LEGORACERS2 0x531e28 cSkelBodyBase
class cSkelMobile : public cSkelBase {
public:
	cSkelMobile(void* p_desc); // 0x452460, out of line

	void FUN_004524c0(cSkelOwner* p_owner, int p_a);
	void FUN_004525b0(float p_time, int p_a);
	void FUN_00452a40(const sQuat* p_rot);
	void FUN_00452a80(float p_time);
	void FUN_00453210(int p_index);

	virtual int VTable0x20(); // 0x452fc0
	virtual int VTable0x24(); // 0x452dd0
	virtual int VTable0x50(); // 0x4524b0: size
	virtual int Body0x34(sSkelContact* p_contact); // 0x452b30 (the body's slot 13)

	cSkelOwner* m_unk0x2a4;      // 0x2a4
	unsigned int m_unk0x2a8;     // 0x2a8
	sVec3 m_unk0x2ac;            // 0x2ac
	sVec3 m_unk0x2b8;           // 0x2b8
	sVec3 m_unk0x2c4;           // 0x2c4
	sVec3 m_unk0x2d0;           // 0x2d0
	sVec3 m_unk0x2dc;           // 0x2dc
	int m_unk0x2e8;              // 0x2e8
	int m_unk0x2ec;              // 0x2ec
	float m_unk0x2f0;            // 0x2f0
	float m_unk0x2f4;            // 0x2f4
	float m_unk0x2f8;            // 0x2f8 timer
	int m_unk0x2fc;              // 0x2fc
	int m_unk0x300;              // 0x300
	int m_unk0x304;              // 0x304
	int m_unk0x308;              // 0x308
	cSkelUnk30c* m_unk0x30c[8];  // 0x30c
	int m_unk0x32c;              // 0x32c
	float m_unk0x330;            // 0x330
	int m_unk0x334;              // 0x334
	int m_unk0x338;              // 0x338
	float m_unk0x33c[8][3];      // 0x33c
};

#define SKELMOBILE_H_DONE
#include "skelfwd.h" // the cMiniFigPart / cBonusPerson forwarders, if their headers are complete

#endif // SKELMOBILE_H
