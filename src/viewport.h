#ifndef VIEWPORT_H
#define VIEWPORT_H

// Viewport rectangle (x, y, width, height); the camera initialises it to -1.
// SIZE 0x10
struct sViewport {
	sViewport() : m_x(-1), m_y(-1), m_width(-1), m_height(-1) {}
	sViewport(int p_x, int p_y, int p_width, int p_height)
		: m_x(p_x), m_y(p_y), m_width(p_width), m_height(p_height)
	{
	}

	int m_x;      // 0x00
	int m_y;      // 0x04
	int m_width;  // 0x08 0: whole screen
	int m_height; // 0x0c
};

#endif // VIEWPORT_H
