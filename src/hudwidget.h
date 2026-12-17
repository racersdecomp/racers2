#ifndef HUDWIDGET_H
#define HUDWIDGET_H

#include "menuitems.h"
#include "vec2.h"


// Base class of the widgets drawn by the two selector classes at 0x42b3a0 and 0x42c0a0
// (hudmodelselect.h, hudiconselect.h), and the engine pieces those units call. The class
// names are guesses: the code lives next to the HUD position data (cMapMarker follows) and every
// widget keeps an overlay sprite pair.

// 2D / 3D / 4D float vectors and the packed colour. None of them has an out-of-line constructor;
// the inline value constructors give the stores of the dynamic initialisers of the globals.
// The pixel rectangle passed by value to the camera is camera.h cRect (PS2 cRect).

// ---------------------------------------------------------------------------
// Not decompiled yet.
// ---------------------------------------------------------------------------

// The camera resource at 0x4290b0 is a cCamera (camera.h); its rectangle is cCamera::SetDimensions(cRect).

// The select screen's figure (0x429180 hands it out) is a cLegoMiniFig (minifig.h).

// The manager at *0x554470 (the Game Manager's m_unk0x78; ctor 0x426f20, 0x4f8 bytes) is w/g38's
// cSecondaryManager (gameflow.h, included at the end of this header); cHudResources is its typedef (gamemanager.h).

// The 0xa0-byte scene that places a car's bricks (0x46a2e0 ...) is cCarDisplay.


// The widget base class (vtable 0x530200) is w/g21's cMenuItem (menuitems.h). This is the view the
// HUD selectors (w/g3) were written against: no members or virtuals of its own, the bounds as
// sPoint.
class __declspec(novtable) cHudWidget : public cMenuItem {
public:
	cHudWidget(int p_id) : cMenuItem(p_id) {}

	sPoint& HudMin() { return *(sPoint*) &m_boundsMin; } // 0x28
	sPoint& HudMax() { return *(sPoint*) &m_boundsMax; } // 0x30
};


#endif // HUDWIDGET_H
