#ifndef STUBS_G6_H
#define STUBS_G6_H

// Provisional declarations of classes and functions that the units 0x47e130 - 0x4815a0 call but that
// are not decompiled yet (worker g6). Placeholder bodies are in stubs_g6.cpp. Fold into stubs.h when
// integrating.

#include "stubs.h"
#include "objectlist.h"

// ---------------------------------------------------------------------------
// Event system (0x47c000 - 0x480360, called from event.cpp)
// ---------------------------------------------------------------------------

// Camera state copied by cCinematicCamera::FUN_0045bcc0, 0x5c bytes; it is also the state of a shot
// event (cEvent0x53336c::m_shot). The first dword is the shot kind (1 - 9 = the "$shot" tokens).
// SIZE 0x5c
struct sShotStateData {
	int m_kind;      // 0x00
	int m_unk0x04;   // 0x04
	int m_unk0x08;   // 0x08
	int m_unk0x0c;   // 0x0c
	int m_unk0x10;   // 0x10
	void* m_unk0x14; // 0x14 pointer to a position (an object's +0x58)
	int m_unk0x18;   // 0x18
	sVec3 m_unk0x1c; // 0x1c
	sVec3 m_unk0x28; // 0x28
	void* m_unk0x34; // 0x34
	float m_unk0x38; // 0x38
	sVec3 m_unk0x3c; // 0x3c
	void* m_unk0x48; // 0x48
	void* m_unk0x4c; // 0x4c
	void* m_unk0x50; // 0x50
	float m_unk0x54; // 0x54
	float m_unk0x58; // 0x58
};

extern void* g_unk0x5435c4;

// The flag bits of cObject::m_flags that the events set.
struct sFlagBits {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_bit2 : 1;
	unsigned int m_bit3 : 1;
	unsigned int m_bit4 : 1;
};

// The default shot state, copied into every shot event.
extern sShotStateData g_unk0x56fa28;

// The constructor copies the default (a rep movsd of 0x17 dwords).
// SIZE 0x5c
struct sShotState : public sShotStateData {
	sShotState() { *(sShotStateData*) this = g_unk0x56fa28; }
};

// The camera used by cinematics (accessor 0x45ba20).
class cCinematicCamera {
public:
	void FUN_0045bcc0(int p_index, sShotState* p_shot);
};
cCinematicCamera* FUN_0045ba20();

// Object with a position at +0x58 (the event list's actors).
class cEventObject : public cObject {
public:
	virtual int VTable0x50() { return 0; }
	sVec3 m_pos; // 0x58
};

// Body of an object that has a cMobileBody at +0x58.
class cEventBody {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20(void* p_a) = 0;
	virtual void VTable0x24(void* p_a) = 0;

	cObject* m_owner; // 0x04
	int m_unk0x08;    // 0x08
};

// Object with an embedded body at +0x58.
class cEventMobile : public cObject {
public:
	virtual int VTable0x50() { return 0; }
	cEventBody* FUN_inline_Body() { return (cEventBody*) ((char*) this + 0x58); }

	void FUN_004d7460();
	char m_unk0x58[0xc]; // 0x58 (the body)
	float m_unk0x64;     // 0x64
};

// Record of the table at 0x53e3c0, 0x344 bytes each.
struct sUnk0x53e3c0 {
	char m_unk0x00[0x5c];
	int m_unk0x5c;
	char m_unk0x60[0x344 - 0x60];
};
extern sUnk0x53e3c0* g_unk0x53e3c0;

struct sEventListInner {
	char m_unk0x00[0x58];
	int m_unk0x58;
};

// The event list the parser fills ("cEventList" in the script source).
class cEventList {
public:
	void FUN_0047fe40(int p_a);
	cEventObject* FUN_004801a0(int p_index);
	float FUN_0047d0b0(float p_a, int p_b);
	void FUN_00480060();
	void FUN_004800f0();
	void FUN_00480140(int p_a, int p_b, int p_c, int p_d, float p_e);
	void FUN_00480210(float p_a, float p_b);
	void FUN_00480270(float p_a, float p_b, float p_c);

	char m_unk0x00[0x60];
	sEventListInner* m_unk0x60; // 0x60
};

// Actors addressed by events.
class cEventActor {
public:
	void FUN_0047c780(const sName24* p_name, float p_a, float p_b);
	void FUN_0047c870(int p_a, float p_b);
	void FUN_0047c900(int p_a);
	void FUN_0047c940(sVec3* p_a);
	void FUN_0047c970(sVec3* p_a);
	void FUN_0047c9c0(int p_a, sVec3* p_b);
};

// Buffer allocated by cEvent0x53336c::FUN_004807d0 (0x30 bytes).
class cEventBuffer {
public:
	cEventBuffer() : m_unk0x10(0) {}
	~cEventBuffer() {}

	cEventBuffer* FUN_0045dc40(int p_a);

	char m_unk0x00[0x10];
	int m_unk0x10; // 0x10
	char m_unk0x14[0x30 - 0x14];
};

// The camera target of a shot: a cUnk0x54 (vtable 0x531c3c) whose slot 0x48 is the scalar deleting
// destructor.
class cShotTarget {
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
	virtual void VTable0x44() = 0;
	virtual ~cShotTarget() {}
};

// Objects reached through the globals 0x55448c, 0x679b70, 0x554490, 0x5544a0 and 0x55449c.
class cUnk0x55448c {
public:
	float FUN_00439060();
};

class cUnk0x679b70 {
public:
	void FUN_004b7910(const sName24* p_name, int* p_out);
};

class cUnk0x554490 {
public:
	void FUN_0045feb0(int p_a, const sName24* p_name, float p_b, int p_c);

	char m_unk0x00[0x6c];
	int m_unk0x6c; // 0x6c
};

class cUnk0x478dd0 {
public:
	void FUN_00478dd0(int p_a, int p_b);
};

class cUnk0x470630 {
public:
	void FUN_00470630(sVec3* p_pos);
};

class cUnk0x46ff90 {
public:
	void FUN_0046ff90(float p_a, float p_b, int p_c);
};

struct sUnk0x5544a0 {
	char m_unk0x00[0x58];
	cUnk0x478dd0* m_unk0x58; // 0x58
};

struct sUnk0x55449c {
	char m_unk0x00[0x58];
	cUnk0x470630* m_unk0x58; // 0x58
	char m_unk0x5c[0x68 - 0x5c];
	cUnk0x46ff90* m_unk0x68; // 0x68
};

extern cUnk0x55448c* g_unk0x55448c;
extern cUnk0x679b70* g_unk0x679b70;
extern cUnk0x554490* g_unk0x554490;
extern sUnk0x5544a0* g_unk0x5544a0;
extern sUnk0x55449c* g_unk0x55449c;

int FUN_0045fe80(int p_a);
void FUN_004b9830(int p_a);

// ---------------------------------------------------------------------------
// Overlay sprites (0x4b2d10, decompiled in another worker's overlay.h; provisional here)
// ---------------------------------------------------------------------------

// 2D vector. The default constructor is out of line (0x409190).
// SIZE 0x08
struct sVec2 {
	sVec2();
	sVec2(float p_x, float p_y) : m_x(p_x), m_y(p_y) {}

	float m_x; // 0x00
	float m_y; // 0x04
};

// A texture handle whose constructor is out of line (0x40b840, shared with other classes that
// start with a zeroed int).
struct sTexHandle {
	sTexHandle();

	int m_id;
};

// Plain two floats (no constructor).
struct sPoint2 {
	float m_x;
	float m_y;
};

// The uv pair, wrapped so that the descriptor's constructor calls the vector constructor iterator.
struct sSpriteUv {
	sVec2 m_v[2];
};

// SIZE 0x54
struct sOverlaySpriteDesc {
	sOverlaySpriteDesc() : m_color(0xffffffff), m_texture(0)
	{
		*(sVec2*) &m_rect[0] = *(sVec2*) &m_rect[1] = sVec2(0.0f, 0.0f);
		*(sVec2*) &m_clip[0] = sVec2(0.0f, 0.0f);
		*(sVec2*) &m_clip[1] = sVec2(1.0f, 1.0f);
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
	}

	sPoint2 m_rect[2];    // 0x00
	sPoint2 m_clip[2];    // 0x10
	float m_tileW;        // 0x20
	float m_tileH;        // 0x24
	unsigned int m_color; // 0x28 ARGB, alpha at 0x2b
	int m_texture;        // 0x2c
	sSpriteUv m_uv[1];    // 0x30
	int m_unk0x40;        // 0x40
	int m_unk0x44;        // 0x44
	int m_mode;           // 0x48
	int m_viewport;       // 0x4c
	int m_layer;          // 0x50
};

// SIZE 0x58
struct sOverlaySprite {
	void FUN_004b2e00();                 // free
	void FUN_004b2e20(int p_visible);
	void FUN_004b2e40(const sVec2* p_pos);
	void FUN_004b3070(int p_layer);

	unsigned int m_flags;      // 0x00
	sOverlaySpriteDesc m_desc; // 0x04
};

// The overlay manager at 0x655228.
class cOverlayMgr {
public:
	sOverlaySprite* FUN_004b33b0(const sOverlaySpriteDesc* p_desc);
};
extern cOverlayMgr g_unk0x655228;

// ---------------------------------------------------------------------------
// Particle pool (0x4bd250, particlepool.h of another worker; provisional here)
// ---------------------------------------------------------------------------

struct sUnk0x67a318Pair {
	sUnk0x67a318Pair() {}

	float m_unk0x00; // 0x00
	float m_unk0x04; // 0x04
};

// SIZE 0x14
struct sUnk0x67a318Tex {
	sUnk0x67a318Tex() : m_unk0x00(0) {}

	int m_unk0x00;                 // 0x00
	sUnk0x67a318Pair m_unk0x04[2]; // 0x04
};

// SIZE 0x68
struct sUnk0x67a318Node {
	sUnk0x67a318Node() : m_prev(0), m_next(0) {}

	sVec3 m_unk0x00;           // 0x00
	int m_unk0x0c;             // 0x0c
	sVec3 m_unk0x10;           // 0x10
	int m_unk0x1c;             // 0x1c
	sUnk0x67a318Tex m_unk0x20; // 0x20
	float m_unk0x34;           // 0x34
	float m_unk0x38;           // 0x38
	float m_unk0x3c;           // 0x3c
	int m_unk0x40;             // 0x40
	int m_unk0x44;             // 0x44
	int m_unk0x48;             // 0x48
	char m_unk0x4c[0x14];      // 0x4c
	sUnk0x67a318Node* m_prev;  // 0x60
	sUnk0x67a318Node* m_next;  // 0x64
};

class cParticlePool {
public:
	sUnk0x67a318Node* FUN_004bd4f0();
	void FUN_004bd590(sUnk0x67a318Node* p_node);
};
extern cParticlePool g_unk0x67a318;

// ---------------------------------------------------------------------------
// cGeneralMobile (0x4bcd90, decompiled in another worker's generalmobile.h; provisional here)
// ---------------------------------------------------------------------------

// The physical part of a cGeneralMobile, at +0x58 (constructor 0x4a6070).
class cMobileBody {
public:
	cMobileBody(cObject* p_owner, sPlacementDesc* p_desc);
	virtual void FUN_0042f210() = 0;
	virtual void FUN_0042f230() = 0;
	virtual int FUN_00403920() = 0;
	virtual void FUN_004a6460() = 0;
	virtual void FUN_00403930(int) = 0;
	virtual sVec3* FUN_0042f2b0() = 0;
	virtual sQuat* FUN_0042f2d0() = 0;
	virtual void FUN_0042f2f0() = 0;
	virtual void FUN_0042f310() = 0;
	virtual void FUN_0042f350() = 0;
	virtual void FUN_00496120() = 0;
	virtual void FUN_00433480() = 0;
	virtual void FUN_00433490() = 0;
	virtual int FUN_00403900(int) = 0;
	virtual void FUN_00403930b(int) = 0;
	virtual void FUN_004038e0(int, int) = 0;
	virtual void FUN_0042f190() = 0;
	virtual void FUN_0042f1d0() = 0;
	virtual ~cMobileBody() {}
	virtual void FUN_0042f240() = 0;

	cObject* m_owner;             // 0x04
	int m_unk0x08;                // 0x08
	char m_unk0x0c[0x128 - 0x0c]; // 0x0c
};

// Description of a cGeneralMobile. SIZE 0xf0
struct sGeneralMobileDesc : public sObjectDesc {
	char m_unk0x60[0x6c - 0x60]; // 0x60
	sFileName m_model;           // 0x6c
	unsigned int m_mobileFlags;  // 0xec
};

// Moving scenery object. SIZE 0x180
// VTABLE: LEGORACERS2 0x5362b4 cObject
// VTABLE: LEGORACERS2 0x536264 cMobileBody
class cGeneralMobile : public cObject, public cMobileBody {
public:
	cGeneralMobile(cTypeId p_type, sGeneralMobileDesc* p_desc);
	virtual ~cGeneralMobile();

	void FUN_004a2f10();
	void FUN_004a2fe0();
	int VTable0x20();
	int VTable0x24();
	void VTable0x4c(int p_a);
};

#endif // STUBS_G6_H
