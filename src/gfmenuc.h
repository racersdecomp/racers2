#ifndef GFMENUC_H
#define GFMENUC_H

#include "overlay.h"

// The frontend's circular selection menu (a ring of up to 6 icons with a centre icon, rotated to the
// selected entry; unit 0x4120c0 - 0x4131b0). It is the object at cGameFlow + 0x88; the name is
// the one the UI cluster uses. All sprites are overlay sprites (overlay.h). The icon sets are
// duplicated: m_icons / m_shadows are the current set, m_fadeIcons / m_fadeShadows a copy that is
// faded out while the menu switches to another mode.
// SIZE 0xac
class cGfMenuC {
public:
	cGfMenuC();                     // 0x4122d0
	void FUN_00412300();            // reset the state (not the sprites)
	void FUN_00412360();            // free the sprites and the circular menu graphics
	void FUN_00412390();            // load the circular menu graphics
	void FUN_004123b0();            // like FUN_00412360
	void FUN_004123e0(int p_fade);  // create the sprites of one set (1: the fading copy, 0: the main set + centre)
	void FUN_004126e0(int p_centre, int p_main, int p_fade);  // free the sprites of the given sets
	void FUN_00412770(float p_time);
	void FUN_00412ca0(float p_angle, sVec2* p_pos, float* p_scale); // icon position and scale at an angle
	void FUN_00412dd0(int p_old);   // copy the main set into the fading set
	void FUN_00412f20(int p_enable);
	int FUN_00412f70(int p_mode);   // build the main set for a mode, returns the number of icons

	sOverlaySprite* m_icons[7];       // 0x00 six icons, [6] (0x18) is the centre icon
	sOverlaySprite* m_shadows[7];     // 0x1c their shadows, [6] (0x34) the centre's
	sOverlaySprite* m_fadeIcons[6];   // 0x38
	sOverlaySprite* m_fadeShadows[6]; // 0x50
	float m_angles[6];                // 0x68 angle of each icon, -1.0 for none
	int m_loaded;                     // 0x80 the circular menu graphics are loaded
	int m_enabled;                    // 0x84
	int m_mode;                       // 0x88 number of icons of the current mode (0: none)
	int m_prevMode;                   // 0x8c
	float m_angle;                    // 0x90 angle of the ring now
	float m_target;                   // 0x94 angle it turns to
	int m_selection;                  // 0x98 the frontend's selection last seen, -1 none
	int m_blink;                      // 0x9c icon that pulses, -1 none
	float m_blinkTimer;               // 0xa0
	int m_fading;                     // 0xa4 a mode switch is being faded
	float m_fadeTimer;                // 0xa8
};

#endif // GFMENUC_H
