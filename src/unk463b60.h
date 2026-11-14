#ifndef UNK463B60_H
#define UNK463B60_H

#include "factoryrefs.h"
#include "display.h"
#include "maths.h"
#include "overlay.h"
#include "profile.h"
#include "unk447190.h"

// Unit 0x463b60 - 0x4654b0: the front-end character builder ("Game Data\Frontend\Ch Builder Bits",
// "CB_HEAD", "CB_HAT", "CB_TORSO", "CB_LEGS"). All class names are guesses.

// Object description built by the constructor at 0x44e420 (0x60 bytes, an sObjectDesc).
struct sUnk0x44e420Desc : public sObjectDesc {
	sUnk0x44e420Desc(cObject* p_owner, int p_type, int p_a, int p_b, int p_c, const sName24* p_name); // 0x44e420
};

// A list of sprites (0x404 bytes). The constructor (0x460680) is empty and out of line.
class cUnk0x460680 {
public:
	cUnk0x460680();
	~cUnk0x460680() { ((cUnk0x5543f8*) this)->FUN_00479030(); } // 0x479030: the shared empty function
	void FUN_00460900();
	void FUN_004608d0();

	char m_unk0x00[0x400]; // 0x00
	int m_unk0x400;        // 0x400 number of sprites
};

// Elements of the two tables the scrolling menu is filled from (0x544b98: 0x10 bytes each, count at
// 0x544be8; 0x544bf0: 0x44 bytes each, count at 0x5454f8).
struct sUnk0x544b98 {
	char m_unk0x00[0x10];
};
struct sUnk0x544bf0 {
	char m_unk0x00[0x44];
};

// The scrolling menu ("Memory for cScrollingMenu"); only the part this unit touches is declared.
// SIZE 0x230c (guess: up to the next member of the character builder)
class cScrollingMenu {
public:
	cScrollingMenu(int p_count); // 0x4609e0
	~cScrollingMenu();           // 0x460a50
	void FUN_00460a60();
	void FUN_00460b10(sUnk0x544b98* p_a);
	void FUN_00460b60(sUnk0x544bf0* p_a, int p_b);
	void FUN_00460cd0();
	void FUN_00460f10();
	void FUN_00461260(int p_a);
	void FUN_004612a0();
	void FUN_00461b80(int p_a, int p_b, int p_c);
	void FUN_004618d0(int p_a);

	char m_unk0x00[0x230c]; // 0x00
};

// Pixel rectangle passed by value to the camera.
struct sUnk0x4ba810Rect {
	sUnk0x4ba810Rect(int p_x, int p_y, int p_w, int p_h) : m_x(p_x), m_y(p_y), m_w(p_w), m_h(p_h) {}
	int m_x;
	int m_y;
	int m_w;
	int m_h;
};

// Camera held in the resource slot 0x2724 of the character builder.
class cUnk0x4ba810 {
public:
	void FUN_004ba810(sUnk0x4ba810Rect p_rect);
	void FUN_004ba3b0();
	void FUN_004bb120(sVec3* p_eye, sVec3* p_target, sVec3* p_up);

	char m_unk0x00[0x1a4];
	float m_unk0x1a4; // 0x1a4 field of view?
};

// Message handled by cCharBuilder::FUN_004653b0 (type 0..3; the value is at 0x08).
struct sUnk0x4653b0Msg {
	int m_type;      // 0x00
	int m_unk0x04;   // 0x04
	int m_value;     // 0x08
};

struct sUnk0x570d88Vec4 {
	float m_x;
	float m_y;
	float m_z;
	float m_w;
};

// One directional light of the builder scene, as stored in the table at 0x570d88 (two entries)
// and copied into the light object.
// SIZE 0x3c
struct sUnk0x570d88 {
	sUnk0x570d88Vec4 m_diffuse;  // 0x00
	sUnk0x570d88Vec4 m_specular; // 0x10
	sUnk0x570d88Vec4 m_ambient;  // 0x20
	sVec3 m_direction;           // 0x30
};

// The light part of a light object (it starts at +0x58).
struct sUnk0x4292a0Params {
	sUnk0x570d88Vec4 m_diffuse;  // 0x00
	sUnk0x570d88Vec4 m_specular; // 0x10
	sUnk0x570d88Vec4 m_ambient;  // 0x20
	char m_unk0x30[0x0c];        // 0x30
	sVec3 m_direction;           // 0x3c
};

// Light resource (0x4292a0).
class cUnk0x4292a0 {
public:
	void FUN_004bef60();

	char m_unk0x00[0x58];
	sUnk0x4292a0Params m_params; // 0x58
};

// Scene resource (0x429220); its ambient colour is at +0x8c.
class cUnk0x429220 {
public:
	void FUN_004bedb0();

	char m_unk0x00[0x8c];
	sColor m_ambient; // 0x8c
};

// Character database behind 0x554494 (only the fields this unit reads).
class cUnk0x554494 {
public:
	char m_unk0x00[0x458];
	int m_unk0x458; // 0x458
	int m_unk0x45c; // 0x45c
	int m_unk0x460; // 0x460
	int m_unk0x464; // 0x464
	int m_unk0x468; // 0x468
	int m_unk0x46c; // 0x46c
	int m_unk0x470; // 0x470
};

extern cUnk0x554494* g_unk0x554494;
// Pointer at 0x53e3bc; the builder reads 4 ints at +0x7f6c + 0x10 * (character index).
extern char* g_unk0x53e3bc;
struct sUnk0x53e3bcEntry {
	int m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
};

// Resource manager behind 0x554470 (textures? models?).
class cUnk0x554470 {
public:
	int FUN_00429180(void** p_ptr);
	int FUN_004290b0(void** p_ptr);
	int FUN_00429220(void** p_ptr);
	int FUN_004292a0(void** p_ptr);
	void FUN_00429130(void** p_ptr, int p_handle);
	void FUN_004291e0(void** p_ptr, int p_handle);
	void FUN_00429280(void** p_ptr, int p_handle);
	void FUN_00429320(void** p_ptr, int p_handle);
};

extern cUnk0x554470* g_unk0x554470;

// Object behind 0x554490 (+0x5c: an int).
class cUnk0x554490 {
public:
	void FUN_00460050(int p_a);
	void FUN_0045faf0(int p_a, int p_b, float p_c, int p_d);

	char m_unk0x00[0x5c]; // 0x00
	int m_unk0x5c;        // 0x5c
};

extern cUnk0x554490* g_unk0x554490;

extern int g_unk0x544be8;
extern sUnk0x544b98 g_unk0x544b98[];
extern int g_unk0x5454f8;
extern sUnk0x544bf0 g_unk0x544bf0[];

// The renderer g_unk0x549dfc (stubs.h), seen through the one function this unit calls.
class cUnk0x549dfcB {
public:
	void FUN_004c0ee0(int p_a, int p_b);
};

// SIZE 0x27b0 (at least)
class cCharBuilder {
public:
	cCharBuilder();
	~cCharBuilder();

	void FUN_00464700();
	void FUN_004647c0();
	void FUN_00464840();
	void FUN_004648c0();
	void FUN_00464a60();
	void FUN_00464aa0();
	void FUN_00464bb0();
	void FUN_00464c20();
	void FUN_00464d30();
	void FUN_00465210(int p_a, int p_b);
	int FUN_00465240(sUnk0x4653b0Msg* p_msg);
	void FUN_004653b0(sUnk0x4653b0Msg* p_msg);

	int m_unk0x00;                  // 0x00
	int m_unk0x04;                  // 0x04
	int m_unk0x08;                  // 0x08
	cUnk0x460680 m_unk0x0c;         // 0x0c
	cScrollingMenu m_unk0x410;      // 0x410
	void* m_unk0x271c;              // 0x271c
	int m_unk0x2720;                // 0x2720
	void* m_unk0x2724;              // 0x2724
	int m_unk0x2728;                // 0x2728
	void* m_unk0x272c;              // 0x272c
	int m_unk0x2730;                // 0x2730
	void* m_unk0x2734[2];           // 0x2734
	int m_unk0x273c[2];             // 0x273c
	int m_unk0x2744;                // 0x2744
	int m_unk0x2748;                // 0x2748
	int m_unk0x274c;                // 0x274c
	int m_unk0x2750;                // 0x2750
	int m_unk0x2754;                // 0x2754
	float m_unk0x2758;              // 0x2758
	sOverlaySprite* m_unk0x275c;    // 0x275c
	sOverlaySprite* m_unk0x2760;    // 0x2760
	char m_unk0x2764[0x2768 - 0x2764]; // 0x2764
	int m_unk0x2768;                // 0x2768
	int m_unk0x276c;                // 0x276c
	char m_unk0x2770[0x2774 - 0x2770]; // 0x2770
	cOverlayText* m_unk0x2774;      // 0x2774
	cOverlayText* m_unk0x2778;      // 0x2778
	cOverlayText* m_unk0x277c;      // 0x277c
	cOverlayText* m_unk0x2780;      // 0x2780
	cOverlayText* m_unk0x2784;      // 0x2784
	int m_unk0x2788;                // 0x2788
	int m_unk0x278c;                // 0x278c
	int m_unk0x2790;                // 0x2790
	int m_unk0x2794;                // 0x2794
	int m_unk0x2798;                // 0x2798
	int m_unk0x279c;                // 0x279c
	int m_unk0x27a0;                // 0x27a0
	int m_unk0x27a4;                // 0x27a4
	int m_unk0x27a8;                // 0x27a8
	int m_unk0x27ac;                // 0x27ac
	int m_unk0x27b0;                // 0x27b0
};

#endif // UNK463B60_H
