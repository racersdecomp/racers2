#ifndef UNK463B60_H
#define UNK463B60_H

#include "maths.h"
#include "camera.h"
#include "light.h"
#include "scrollingmenu.h"
#include "gameflow.h"
#include "voiceplayer.h"
#include "characterinfo.h"

struct cFont;
struct cOverlay;
class cTextString;
class cSecondaryControls;

// Unit 0x463b60 - 0x4654b0: the front-end character builder ("Game Data\Frontend\Ch Builder Bits",
// "CB_HEAD", "CB_HAT", "CB_TORSO", "CB_LEGS"). All class names are guesses.

// Object description built by the constructor at 0x44e420: sInitLegoMiniFig (minifigfactory.h).
typedef sInitLegoMiniFig sUnk0x44e420Desc;

// The sprite list (0x404 bytes, ctor 0x460680) and the scrolling menu (0x230c, ctor 0x4609e0) are
// scrollingmenu.h's cStaticOverlayManager / cScrollingMenu; the two tables the menu is filled from hold its
// sInitScrollingMenuTier (0x544b98, count at 0x544be8) and cScrollingMenu::sInitScrollingMenuItem
// (0x544bf0, count at 0x5454f8) entries.
typedef cStaticOverlayManager cUnk0x460680;

// Pixel rectangle passed by value to the camera: cRect (camera.h).
typedef cRect sUnk0x4ba810Rect;

// Camera held in the resource slot 0x2724 of the character builder: cCamera (camera.h; m_fov at 0x1a4).
typedef cCamera cUnk0x4ba810;

// Character database behind 0x554494: cBodypartManager (minifigfactory.h).
// Pointer at 0x53e3bc; the builder reads 4 ints at +0x7f6c + 0x10 * (character index).
struct sGameData; // gamesettings.h
// Resource manager behind 0x554470: cSecondaryManager (unk554470.h).

// Object behind 0x554490: cUnk0x554490 (unk554490.h; +0x5c: an int).

extern int g_unk0x544be8;
extern sInitScrollingMenuTier CharacterBuilderMenuTiers[];
extern int g_unk0x5454f8;
extern cScrollingMenu::sInitScrollingMenuItem g_unk0x544bf0[];


// SIZE 0x27b4 (0x4270a0 pushes exactly this for `new cCharacterBuilderManager`)
class cCharacterBuilderManager {
public:
	// UNSURE-NAME (no PS2 enums): the menu tiers in order (their CB_* animations and body parts).
	enum eBuilderStep {
		eBuilderInactive = -1,
		eBuilderHead,
		eBuilderHat,
		eBuilderTorso,
		eBuilderLegs,
		eBuilderConfirm,
		eBuilderFinished
	};
	// UNSURE-NAME: the items of the confirm tier (tick.tga / cross2.tga).
	enum eConfirmItem { eConfirmAccept, eConfirmRedo };
	// UNSURE-NAME: the menu move the preview sprites slide with (MoveLeft / Right / Up / Down).
	enum eSlideDirection { eSlideLeft = 1, eSlideRight, eSlideUp, eSlideDown };
	// UNSURE-NAME: cScrollingMenu::CheckMouseActivation's results.
	enum eMouseActivation { eMouseLeftArrow = 1, eMouseRightArrow, eMouseIcon };

	cCharacterBuilderManager();
	~cCharacterBuilderManager();

	void Initialise(cFont* p_font);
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
	int SelectBodyPart(sMenuSelection& p_item);
	void ApplyBodyPart(sMenuSelection& p_item);

	int m_unk0x00;                  // 0x00
	int m_unk0x04;                  // 0x04
	cFont* m_unk0x08;               // 0x08 the font
	cUnk0x460680 m_unk0x0c;         // 0x0c
	cScrollingMenu m_unk0x410;      // 0x410
	cLegoMiniFig* m_unk0x271c;      // 0x271c
	int m_unk0x2720;                // 0x2720
	cCamera* m_unk0x2724;           // 0x2724
	int m_unk0x2728;                // 0x2728
	cAmbientLight* m_unk0x272c;     // 0x272c
	int m_unk0x2730;                // 0x2730
	cDirectionalLight* m_unk0x2734[2]; // 0x2734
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
	cFont* m_unk0x2770;             // 0x2770 copy of the font
	cTextString* m_unk0x2774;      // 0x2774
	cTextString* m_unk0x2778;      // 0x2778
	cTextString* m_unk0x277c;      // 0x277c
	cTextString* m_unk0x2780;      // 0x2780
	cTextString* m_unk0x2784;      // 0x2784
	int m_unk0x2788;                // 0x2788
	int m_unk0x278c;                // 0x278c
	int m_unk0x2790;                // 0x2790
	int m_unk0x2794;                // 0x2794
	sCharacterInfo m_character;     // 0x2798 the parts picked so far
	int m_unk0x27a8;                // 0x27a8
	int m_unk0x27ac;                // 0x27ac
	float m_unk0x27b0;              // 0x27b0
};

#endif // UNK463B60_H
