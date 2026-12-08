#ifndef UNK463B60_H
#define UNK463B60_H

#include "factoryrefs.h"
#include "display.h"
#include "maths.h"
#include "overlay.h"
#include "profile.h"
#include "unk447190.h"
#include "camera.h"
#include "light.h"
#include "minifigfactory.h"
#include "model.h"
#include "unk554470.h"
#include "unk554490.h"
#include "scrollingmenu.h"
#include "gameflow.h"
#include "inputstate.h"
#include "mousecursor.h"
#include "voiceplayer.h"

// Unit 0x463b60 - 0x4654b0: the front-end character builder ("Game Data\Frontend\Ch Builder Bits",
// "CB_HEAD", "CB_HAT", "CB_TORSO", "CB_LEGS"). All class names are guesses.

// Object description built by the constructor at 0x44e420: sMiniFigDesc (minifigfactory.h).
typedef sMiniFigDesc sUnk0x44e420Desc;

// The sprite list (0x404 bytes, ctor 0x460680) and the scrolling menu (0x230c, ctor 0x4609e0) are
// scrollingmenu.h's cStaticOverlayManager / cScrollingMenu; the two tables the menu is filled from hold its
// sRowDesc (0x544b98, count at 0x544be8) and sItemDesc (0x544bf0, count at 0x5454f8) entries.
typedef cStaticOverlayManager cUnk0x460680;
typedef sRowDesc sUnk0x544b98;
typedef sItemDesc sUnk0x544bf0;

// Pixel rectangle passed by value to the camera: sViewport (camera.h).
typedef sViewport sUnk0x4ba810Rect;

// Camera held in the resource slot 0x2724 of the character builder: cCamera (camera.h; m_fov at 0x1a4).
typedef cCamera cUnk0x4ba810;

// Message handled by cCharacterBuilderManager::ApplyBodyPart (type 0..3; the value is at 0x08).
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
	Vector m_direction;           // 0x30
};

// The light part of a light object (it starts at +0x58).
struct sUnk0x4292a0Params {
	sUnk0x570d88Vec4 m_diffuse;  // 0x00
	sUnk0x570d88Vec4 m_specular; // 0x10
	sUnk0x570d88Vec4 m_ambient;  // 0x20
	char m_unk0x30[0x0c];        // 0x30
	Vector m_direction;           // 0x3c
};

// Light resource (0x4292a0).
class cUnk0x4292a0 {
public:
	void FUN_004bef60() { ((cDirectionalLight*) this)->FUN_004bef60(); } // light.h

	char m_unk0x00[0x58];
	sUnk0x4292a0Params m_params; // 0x58
};

// Scene resource (0x429220); its ambient colour is at +0x8c.
class cUnk0x429220 {
public:
	void FUN_004bedb0() { ((cSceneAmbient*) this)->FUN_004bedb0(); } // light.h

	char m_unk0x00[0x8c];
	sColor m_ambient; // 0x8c
};

// Character database behind 0x554494: cBodypartManager (minifigfactory.h).
// Pointer at 0x53e3bc; the builder reads 4 ints at +0x7f6c + 0x10 * (character index).
struct sGameSettings; // gamesettings.h
extern sGameSettings* gpGameData;
struct sUnk0x53e3bcEntry {
	int m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
};

// Resource manager behind 0x554470: cUnk0x554470 (unk554470.h).

// Object behind 0x554490: cUnk0x554490 (unk554490.h; +0x5c: an int).

extern int g_unk0x544be8;
extern sUnk0x544b98 g_unk0x544b98[];
extern int g_unk0x5454f8;
extern sUnk0x544bf0 g_unk0x544bf0[];

// The renderer gpRenderer: cRenderer (model.h).
typedef cRenderer cUnk0x549dfcB;

// SIZE 0x27b0 (at least)
class cCharacterBuilderManager {
public:
	cCharacterBuilderManager();
	~cCharacterBuilderManager();

	void Initialise(int p_font);
	int Update(float p_time, class cSecondaryControls* p_input);
	void Begin(int p_player);
	void DrawPartOverlays(float p_time);
	void ClipOverlayToViewport(cOverlay* p_sprite);
	void End();
	void Destroy();
	void BuildScrollingMenu();
	void SetUpMiniFig();
	void ReturnMiniFig();
	void SetUpLights();
	void ReturnLights();
	void SetUpCamera();
	void ReturnCamera();
	void InitScrollingState(int p_a, float p_b);
	int SelectBodyPart(sUnk0x4653b0Msg* p_msg);
	void ApplyBodyPart(sUnk0x4653b0Msg* p_msg);

	int m_unk0x00;                  // 0x00
	int m_unk0x04;                  // 0x04
	int m_unk0x08;                  // 0x08
	cUnk0x460680 m_unk0x0c;         // 0x0c
	cScrollingMenu m_unk0x410;      // 0x410
	cLegoMiniFig* m_unk0x271c;      // 0x271c
	int m_unk0x2720;                // 0x2720
	void* m_unk0x2724;              // 0x2724
	int m_unk0x2728;                // 0x2728
	void* m_unk0x272c;              // 0x272c
	int m_unk0x2730;                // 0x2730
	void* m_unk0x2734[2];           // 0x2734
	int m_unk0x273c[2];             // 0x273c
	int m_unk0x2744;                // 0x2744
	int m_unk0x2748;                // 0x2748
	float m_unk0x274c;              // 0x274c time left of the slide
	float m_unk0x2750;              // 0x2750 duration of the slide
	float m_unk0x2754;              // 0x2754 1 / duration
	float m_unk0x2758;              // 0x2758
	cOverlay* m_unk0x275c;    // 0x275c
	cOverlay* m_unk0x2760;    // 0x2760
	int m_unk0x2764;                // 0x2764
	int m_unk0x2768;                // 0x2768
	int m_unk0x276c;                // 0x276c
	int m_unk0x2770;                // 0x2770
	cTextString* m_unk0x2774;      // 0x2774
	cTextString* m_unk0x2778;      // 0x2778
	cTextString* m_unk0x277c;      // 0x277c
	cTextString* m_unk0x2780;      // 0x2780
	cTextString* m_unk0x2784;      // 0x2784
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
	float m_unk0x27b0;              // 0x27b0
};

#endif // UNK463B60_H
