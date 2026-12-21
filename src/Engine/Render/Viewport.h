#ifndef VIEWPORT_H
#define VIEWPORT_H

// Viewport rectangle (x, y, width, height); the camera initialises it to -1.
// SIZE 0x10
struct cRect {
	cRect() : X(-1), Y(-1), Width(-1), Height(-1) {}
	cRect(int p_x, int p_y, int p_width, int p_height)
		: X(p_x), Y(p_y), Width(p_width), Height(p_height)
	{
	}

	int X;      // 0x00
	int Y;      // 0x04
	int Width;  // 0x08 0: whole screen
	int Height; // 0x0c
};

#endif // VIEWPORT_H
