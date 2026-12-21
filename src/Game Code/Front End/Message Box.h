#ifndef TEXTPAIR_H
#define TEXTPAIR_H

#include "Engine/Render/Overlay.h"

// The font holder at 0x5544c4 (cLegoFontManager, Font.h) and the localisation object at 0x55446c
// are Game Manager members (Game Data.h).

// Compilation unit 0x4239d0 - 0x423e10: two overlay texts that show one localised string, split
// into two lines at a space near the middle when it is wider than a limit. No vtable.
// SIZE 0x08
class cMessageBox {
public:
	cMessageBox();
	~cMessageBox(); // PS2 out of line; empty on PC (ICF-folded into 0x479030)
	void Initialise(); // PS2 name (no PC body; return type not attested)
	void ShutDown(); // PS2 name (no PC body; return type not attested)

	void End();                                                      // free
	void Begin(int p_id, const sPoint& p_pos, float p_maxWidth);              // show
	void SetClipWindow(const sPoint& p_min, const sPoint& p_max);                // clip rectangle
	void GetBounds(sPoint& p_min, sPoint& p_max);                            // bounds

	cTextString* m_Texts[2]; // 0x00
};

#endif // TEXTPAIR_H
