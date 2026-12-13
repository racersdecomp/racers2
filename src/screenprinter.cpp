#include "speedconv.h"
#include "screenprinter.h"
#include "fontset.h"
#include "maths.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// Static initialisers of this unit: 0x45f750/0x45f760 (2 pi, from maths.h).

// FUNCTION: LEGORACERS2 0x45f770
cScreenPrint::cScreenPrint(sObjectDesc& p_desc) : cObject(9, &p_desc, 0)
{
}

// Sets a text description's position (a file-local inline helper).
static inline void FUN_inline_SetPos(sTextStringProps& p_desc, float p_x, float p_y)
{
	p_desc.m_pos = sVec2(p_x, p_y);
}

// FUNCTION: LEGORACERS2 0x45f7a0
void cScreenPrint::InitialiseObject()
{
	cObject::InitialiseObject();

	sTextStringProps desc;
	desc.m_font = 0; // no font yet: FixUpFonts sets it once the fonts are loaded
	desc.m_layer = 14;
	float y = 0;
	for (int i = 0; i < 4; i++) {
		FUN_inline_SetPos(desc, 0.1f, y + 0.7f);
		m_texts[i] = g_overlayManager.GetTextString(desc, -1);
		y = y + 0.04f;
	}
}

// FUNCTION: LEGORACERS2 0x45f870
void cScreenPrint::ShutDownObject()
{
	for (int i = 3; i >= 0; i--) {
		if (m_texts[i]) {
			m_texts[i]->Free();
			m_texts[i] = 0;
		}
	}
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x45f8a0
int cScreenPrint::UpdateObject(float p_time)
{
	if (gTheGameManager.m_pFontManager->m_pFonts[FontHandleTextBox] == 0) {
		for (int i = 0; i < 4; i++) {
			ClearString(i);
		}
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x45f8d0
void cScreenPrint::FixUpFonts()
{
	cFont* font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleTextBox];
	for (int i = 0; i < 4; i++) {
		if (m_texts[i]) {
			m_texts[i]->SetFont(*font);
		}
	}
}

// FUNCTION: LEGORACERS2 0x45f900
void cScreenPrint::SetStringText(char* p_text, int p_slot)
{
	if (gTheGameManager.m_pFontManager->m_pFonts[FontHandleTextBox]) {
		m_texts[p_slot]->SetText((unsigned char*) p_text, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x45f930
void cScreenPrint::ClearString(int p_slot)
{
	if (m_texts[p_slot]) {
		m_texts[p_slot]->SetText(-1, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x45f950
void cScreenPrint::PrintSpec(int p_slot, char* p_format, ...)
{
	char buf[512];
	va_list args;
	va_start(args, p_format);
	vsprintf(buf, p_format, args);
	if (strlen(buf) > 512) {
		Fatal("TempString too small in ScreenPrinter()");
	}
	SetStringText(buf, p_slot);
}
