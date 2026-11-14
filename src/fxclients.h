#ifndef FXCLIENTS_H
#define FXCLIENTS_H

#include "maths.h"
#include "model.h"
#include "particlepool.h"

// Unit 0x471160 - 0x473150: several particle / effect clients (no strings, so the names are
// neutral). Each has a six-slot vtable: init, update, queue for drawing, draw(int), shut down
// (slot 4 is the shared 0x4718c0, a tail jump to slot 5), and the real shut down. Their
// constructors and factory registrations are in the next unit (0x473150 onwards).

// A particle's texture block (the five dwords at node + 0x20): texture handle and two corners.
struct sFxTex {
	int m_tex;
	float m_u0;
	float m_v0;
	float m_u1;
	float m_v1;
};

// A vector with a constructor (sVec3 is an aggregate).
struct sFxVec3 {
	sFxVec3(float p_x, float p_y, float p_z) : m_x(p_x), m_y(p_y), m_z(p_z) {}

	float m_x;
	float m_y;
	float m_z;
};

// Common base of the clients in this unit. 0x4718c0 is slot 4 of every vtable here.
class cFxClient {
public:
	virtual void VTable0x00() = 0;        // init
	virtual int VTable0x04() = 0;         // update
	virtual void VTable0x08() = 0;        // queue for drawing
	virtual void VTable0x0c(int p_a) = 0; // draw
	virtual void VTable0x10() { VTable0x14(); } // 0x4718c0
	virtual void VTable0x14() = 0;        // shut down

	int m_unk0x04; // 0x04
};

// One animated quad (vtable 0x532de0): steps through the 4 x 4 frames of its texture.
// SIZE 0x30
class cFxFlipbook : public cFxClient {
public:
	void VTable0x00() { m_node = 0; }     // 0x471180
	int VTable0x04();                     // 0x4711b0
	void VTable0x08();                    // 0x471280
	void VTable0x0c(int p_a) {}
	void VTable0x14();                    // 0x471190

	sUnk0x67a318Node* m_node; // 0x08
	sVec3 m_pos;              // 0x0c
	int m_age;                // 0x18
	int m_life;               // 0x1c
	int m_phase;              // 0x20 frame counter, 16.16: bits 16-17 column, 18+ row
	int m_step;               // 0x24
	int m_limit;              // 0x28
	int m_tex;                // 0x2c texture handle
};

// A burst of up to 1000 particles from the pool (vtable 0x532dc8), all pulled down and slowed
// each update, drawn with a brightness that fades in, holds and fades out.
// SIZE 0xfcc
class cFxBurst : public cFxClient {
public:
	void VTable0x00();                    // 0x471450
	int VTable0x04();                     // 0x4714d0
	void VTable0x08();                    // 0x4715d0
	void VTable0x0c(int p_a);             // 0x4716e0
	void VTable0x14();                    // 0x471480

	sUnk0x67a318Node* m_nodes[1000]; // 0x008
	int m_count;                     // 0xfa8
	sVec3 m_pos;                     // 0xfac
	float m_time;                    // 0xfb8
	float m_duration;                // 0xfbc
	float m_phase;                   // 0xfc0
	float m_phaseStep;               // 0xfc4
	int m_color;                     // 0xfc8
};

#endif // FXCLIENTS_H
