#ifndef GFMENUC_H
#define GFMENUC_H

#include "Engine/Render/Overlay.h"
#include "Game Code/Front End/Menu Types.h"

// The frontend's circular selection menu (a ring of up to 6 icons with a centre icon, rotated to the
// selected entry; unit 0x4120c0 - 0x4131b0). It is the object at cSecondaryManager + 0x88; the name is
// the one the UI cluster uses. All sprites are overlay sprites (Overlay.h). The icon sets are
// duplicated: m_icons / m_pShadowOverlays are the current set, m_pFadeOverlays / m_pFadeShadowOverlays a copy that is
// faded out while the menu switches to another mode.
// SIZE 0xac
class cCircularThing {
public:
	cCircularThing();                     // 0x4122d0
	void Initialise();            // reset the state (not the sprites)
	void ShutDown();            // free the sprites and the circular menu graphics
	void Begin();            // load the circular menu graphics
	void End();            // like ShutDown
	void GrabOverlays(int p_fade);  // create the sprites of one set (1: the fading copy, 0: the main set + centre)
	void ReturnOverlays(int p_centre, int p_main, int p_fade);  // free the sprites of the given sets
	void Update(float p_time);
	void CalcIconPos(float p_angle, sPoint& p_pos, float& p_scale); // icon position and scale at an angle
	void SetUpFadeIcons(eMenuType p_old);   // copy the main set into the fading set
	void SwitchOnOff(int p_enable);
	int SetUpIconsForMenu(eMenuType p_mode);   // build the main set for a mode, returns the number of icons

	cOverlay* m_pOverlays[7];       // 0x00 six icons, [6] (0x18) is the centre icon
	cOverlay* m_pShadowOverlays[7];     // 0x1c their shadows, [6] (0x34) the centre's
	cOverlay* m_pFadeOverlays[6];   // 0x38
	cOverlay* m_pFadeShadowOverlays[6]; // 0x50
	float m_IconAngles[6];                // 0x68 angle of each icon, -1.0 for none
	int m_TexturesLoaded;                     // 0x80 the circular menu graphics are loaded
	int m_Active;                    // 0x84
	int m_NumIconsActive;                       // 0x88 number of icons of the current mode (0: none)
	int m_PrevNumIconsActive;                   // 0x8c
	float m_CurrAngle;                    // 0x90 angle of the ring now
	float m_TargetAngle;                   // 0x94 angle it turns to
	eMenuType m_CurrMenuType;            // 0x98 the frontend's selection last seen, -1 none
	int m_PulsingIcon;                      // 0x9c icon that pulses, -1 none
	float m_PulseTimer;               // 0xa0
	int m_FadeActive;                     // 0xa4 a mode switch is being faded
	float m_FadeTimer;                // 0xa8
};

#endif // GFMENUC_H
