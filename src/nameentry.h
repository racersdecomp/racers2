#ifndef NAMEENTRY_H
#define NAMEENTRY_H

#include "menuitems.h"

// The on-screen keyboard of the front end (unit 0x4242b0 - 0x425820): a menu item (vtable
// 0x530400, 0x1fc bytes, built at 0x4243b0) that edits a name of up to eight characters. It
// shows the characters of the localised string 0xb5 as a grid of up to four rows of ten keys, a
// row of the digits 0 - 9 below it and a row of three buttons (space, backspace, ok), moves the
// selection with the stick / keyboard / mouse and appends the chosen character to the name.
// The names are guesses from the behaviour; the front end (frontend.h) calls it "sPageFlag".
// SIZE 0x1fc
// VTABLE: LEGORACERS2 0x530400
class cNameEntry : public cMenuItem {
public:
	cNameEntry(); // 0x4243b0

	void FUN_00424430(int p_id, const sVec2* p_pos, const wchar_t* p_name, int p_wrap); // build
	void FUN_00424bb0(int p_row, int p_col);                                            // type a key
	void FUN_00424c40();                                                                // backspace
	void FUN_00424c80(int p_on);                                                        // highlight the selected key
	void FUN_00424d10(int p_on);                                                        // highlight the cursor
	void FUN_004251e0(int* p_out, int* p_row, int* p_col);                              // keyboard keys
	wchar_t* FUN_00425460();                                                            // the name once done
	void FUN_00425480(int* p_row, int* p_col, cMouseCursor* p_cursor);                  // key under the pointer

	virtual void VTable0x00();                                              // 0x425610: bounds
	virtual void VTable0x04(sFont* p_font) { m_font = p_font; }             // 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                            // 0x479030
	virtual void VTable0x0c();                                              // 0x424b10: shut down
	virtual int VTable0x10(int* p_changed, sInputDeviceRecord* p_input);   // 0x424d70
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);       // 0x425560: clip

	wchar_t m_name[10];            // 0x48
	cOverlayText* m_nameText[8];   // 0x5c
	cOverlayText* m_cursorText[8]; // 0x7c
	int m_len;                     // 0x9c characters in m_name
	wchar_t m_grid[5][10];         // 0xa0 row 5 of the display (the buttons) is not in the grid
	cOverlayText* m_keys[5][10];   // 0x104
	sOverlaySprite* m_sprites[3];  // 0x1cc space, backspace, ok
	int m_rows;                    // 0x1d8 rows of letters (the digits are in the row after them)
	int m_row;                     // 0x1dc selected row, 5: the buttons
	int m_col;                     // 0x1e0 selected column
	int m_done;                    // 0x1e4 ok was pressed
	float m_mouseX;                // 0x1e8 last pointer position
	float m_mouseY;                // 0x1ec
	int m_hoverRow;                // 0x1f0 key under the pointer
	int m_hoverCol;                // 0x1f4
	int m_lastKey;                 // 0x1f8 keyboard key held at the last poll
};

#endif // NAMEENTRY_H
