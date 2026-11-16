#ifndef TIPBOX_H
#define TIPBOX_H

#include "overlay.h"
#include "mousecursor.h"
#include "gmglobals.h"

// Compilation unit 0x417a00 - 0x4196d0: the pop-up "tip boxes" of the front end. Each box is a nine
// piece frame (sprites taken from the sprite table at 0x554488) with a drop shadow, optionally a
// second frame (the "extra"), that grows and shrinks around a rectangle taken from a source: the
// menu manager (kind 0), a menu item (kind 1 / 2) or a text pair (kind 3). cGfMenuB (the Game
// Flow's m_unk0x84, 0x28 bytes) owns six of them. All names are guesses from behaviour.

class cFrontEnd;
typedef cFrontEnd cUnk0x5544a8; // the menu manager (frontend.h, unk5544a8.h)
class cMenuItem;
class cTextPair;

// SIZE 0x108
class cGfTipBox {
public:
	cGfTipBox(); // 0x417d10

	void FUN_00417d40();                              // reset
	void FUN_00417e30();                              // jmp thunk to FUN_004181c0
	void FUN_00417e40(int p_kind, void* p_source);    // show for a source
	void FUN_00417fd0(int p_main, int p_extra);       // create the sprites
	void FUN_004181c0();                              // free the sprites
	void FUN_00418230();                              // start closing
	void FUN_00418260();                              // hide at once
	void FUN_00418280(float p_time);                  // update
	void FUN_004187f0();                              // clip the source to the box
	void FUN_004189a0();                              // free and reset the geometry
	void FUN_00418a10(int p_phase);                   // start a phase
	void FUN_00418ba0(int p_style, sPoint2* p_pos, sPoint2* p_size, int p_second); // lay out the frame
	int FUN_00418fd0(int* p_style, int* p_extra);     // style of the menu manager's current page
	int FUN_00419090(int p_style, sPoint2* p_pos, sPoint2* p_size, sPoint2* p_extraPos,
		sPoint2* p_extraSize, int* p_dim);            // geometry of the source

	int m_type;                       // 0x00 layer of the frame sprites (6, 7 or 10)
	sOverlaySprite* m_main[9];        // 0x04
	sOverlaySprite* m_shadow[9];      // 0x28
	int m_kind;                       // 0x4c -1 none, 0 menu manager, 1 / 2 menu item, 3 text pair
	void* m_source;                   // 0x50
	int m_phase;                      // 0x54 0 idle, 1 shrink extra, 2 shrink main, 3 grow main, 4 grow extra
	sPoint2 m_velocity;               // 0x58
	float m_timer;                    // 0x60
	int m_unk0x64;                    // 0x64
	int m_style;                      // 0x68 frame style (corner size / sprites)
	int m_newStyle;                   // 0x6c
	sPoint2 m_pos;                    // 0x70 centre
	sPoint2 m_newPos;                 // 0x78
	sPoint2 m_size;                   // 0x80
	sPoint2 m_newSize;                // 0x88
	int m_dim;                        // 0x90
	int m_newDim;                     // 0x94
	sOverlaySprite* m_extra[9];       // 0x98
	sOverlaySprite* m_extraShadow[9]; // 0xbc
	int m_hasExtra;                   // 0xe0
	int m_newHasExtra;                // 0xe4
	sPoint2 m_extraPos;               // 0xe8
	sPoint2 m_newExtraPos;            // 0xf0
	sPoint2 m_extraSize;              // 0xf8
	sPoint2 m_newExtraSize;           // 0x100
};

// The Game Flow's m_unk0x84.
// SIZE 0x28
class cGfMenuB {
public:
	void FUN_00419410();               // create the boxes
	void FUN_00419470();               // free everything
	void FUN_004194c0(int p_hud);
	void FUN_004194f0();
	void FUN_00419520(float p_time);   // update
	void FUN_00419680(int p_enable);

	cGfTipBox* m_boxes[6]; // 0x00
	int m_enabled;         // 0x18
	int m_hud;             // 0x1c
	int m_lastPage;        // 0x20
	int m_lastState;       // 0x24
};

#endif // TIPBOX_H
