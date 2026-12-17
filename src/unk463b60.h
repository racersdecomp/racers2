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

// The front-end character builder ("Game Data\Frontend\Ch Builder Bits"; unit unk463b60.cpp). All class names
// are guesses.

struct sGameData; // gamesettings.h

extern int NumCharacterBuilderMenuTiers;
extern sInitScrollingMenuTier CharacterBuilderMenuTiers[];
extern int NumCharacterBuilderMenuItems;
extern cScrollingMenu::sInitScrollingMenuItem CharacterBuilderMenuItems[];


// SIZE 0x27b4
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
	void InitScrollingState(int p_direction, float p_duration);
	int SelectBodyPart(sScrollingMenuItem& p_item);
	void ApplyBodyPart(sScrollingMenuItem& p_item);

	// Member names are inferred from behaviour (UNSURE-NAME, all of them).
	int m_step;                                // 0x00 eBuilderStep
	int m_player;                              // 0x04
	cFont* m_font;                             // 0x08
	cStaticOverlayManager m_overlays;          // 0x0c the fixed sprites (pegs, logo, frames)
	cScrollingMenu m_menu;                     // 0x410
	cLegoMiniFig* m_miniFig;                   // 0x271c
	int m_miniFigSlot;                         // 0x2720 secondary manager handle, -1 when not held (also the other slots)
	cCamera* m_camera;                         // 0x2724
	int m_cameraSlot;                          // 0x2728
	cAmbientLight* m_ambientLight;             // 0x272c
	int m_ambientLightSlot;                    // 0x2730
	cDirectionalLight* m_directionalLights[2]; // 0x2734
	int m_directionalLightSlots[2];            // 0x273c
	int m_slideDirection;                      // 0x2744 eSlideDirection of the running slide
	int m_nextSlideDirection;                  // 0x2748 taken over when the delay ends
	float m_slideTimeLeft;                     // 0x274c
	float m_slideDuration;                     // 0x2750
	float m_slideRate;                         // 0x2754 1 / duration
	float m_slideDelayLeft;                    // 0x2758 time until the next slide starts
	cOverlay* m_partOverlay;                   // 0x275c preview of the selected part
	cOverlay* m_previousPartOverlay;           // 0x2760 preview sliding out
	int m_partPage;                            // 0x2764 texture page of m_partOverlay
	int m_previousPartPage;                    // 0x2768 texture page of m_previousPartOverlay
	int m_pegTexture;                          // 0x276c
	cFont* m_unk0x2770;                        // 0x2770 copy of the font
	cTextString* m_firstPromptText;            // 0x2774
	cTextString* m_firstPromptShadow;          // 0x2778
	cTextString* m_secondPromptText;           // 0x277c
	cTextString* m_secondPromptShadow;         // 0x2780
	cTextString* m_playerNameText;             // 0x2784
	int m_firstTorsoID;                        // 0x2788 part ID of menu item 0 (menus offer the last 8 parts)
	int m_firstLegsID;                         // 0x278c
	int m_firstHeadID;                         // 0x2790
	int m_firstFaceID;                         // 0x2794
	sCharacterInfo m_character;                // 0x2798 the parts picked so far
	int m_male;                                // 0x27a8 set from the face picked
	int m_applyPending;                        // 0x27ac apply the selection once the menu has stopped
	float m_finishedTime;                      // 0x27b0 time spent on the finished step
};

#endif // UNK463B60_H
