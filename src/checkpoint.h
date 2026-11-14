#ifndef CHECKPOINT_H
#define CHECKPOINT_H

#include "generalmobile.h"

#include "generalstatic.h"

// Unit 0x4bb9d0 - 0x4bcd88: race checkpoints (cCheckPoint) and the per-race supervisor that tracks
// each racer's progress through them (cCheckPointSupervisor), with their factories.

class cCheckPointSupervisor;

// sVec3 helper that is not in maths.h (0x43d230, outside this unit).
struct sVec3Sub : public sVec3 {
	void FUN_0043d230(const sVec3& p_other); // this -= other
};

// Lap timer, created by the lap timer manager for each racer (0x4c1be0, not in this unit).
// Provisional: only the fields this unit touches.
class cLapTimer {
public:
	int FUN_004c1930(); // nonzero: new best lap?

	void FUN_inline_Reset()
	{
		m_unk0x60 = 0;
		m_unk0x5c = 0;
		m_unk0x68 = 0;
		m_unk0x64 = 0;
		m_unk0x84 = 0;
		m_unk0x78 = 0;
	}

	char m_unk0x00[0x58]; // 0x00
	int m_unk0x58;        // 0x58 stopped
	int m_unk0x5c;        // 0x5c
	int m_unk0x60;        // 0x60
	int m_unk0x64;        // 0x64
	int m_unk0x68;        // 0x68
	char m_unk0x6c[0x0c]; // 0x6c
	int m_unk0x78;        // 0x78
	char m_unk0x7c[0x08]; // 0x7c
	int m_unk0x84;        // 0x84
};

// "Lap Timer Manager" object (constructor 0x4c1a10, vtable 0x5363d8; not in this unit).
// Provisional.
// SIZE 0x80
class cLapTimerManager : public cObject {
public:
	cLapTimerManager(const sObjectDescHeader& p_desc); // 0x4c1a10

	cLapTimer* FUN_004c1be0(int p_laps, int p_a); // create a lap timer

	char m_unk0x58[0x80 - 0x58]; // 0x58
};

// Line drawing colour for the debug display.
struct sColour {
	unsigned char m_r; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_b; // 0x02
	unsigned char m_a; // 0x03
};

void FUN_004e8b40(sColour* p_colour);                                         // set line colour
void FUN_004e89e0(sVec3* p_from, sVec3* p_dir, float p_head, float p_length); // draw an arrow

// sVec3 with the constructor sRacerProgress's initialiser list needs (maths.h's sVec3 has none).
struct sVec3Init : public sVec3 {
	sVec3Init() {}
	sVec3Init(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// Progress of one racer through the checkpoints, 0x44 bytes.
struct sRacerProgress {
	sRacerProgress(cGeneralMobile* p_racer = 0, int p_checkPoint = 0);
	~sRacerProgress(); // 0x479030, the shared empty function

	void FUN_inline_UpdatePos() { m_lastPos = *m_racer->FUN_0042f2b0(); }

	sVec3* FUN_004bca80();
	void FUN_004bcb10();
	void FUN_004bcba0(int p_laps, int p_loop);

	cGeneralMobile* m_racer; // 0x00
	sVec3 m_lastPos;         // 0x04
	int m_checkPoint;        // 0x10 last checkpoint passed
	int m_nextCheckPoint;    // 0x14 nearest next checkpoint
	float m_distance;        // 0x18 to the next checkpoint
	sVec3Init m_direction;   // 0x1c to the next checkpoint
	int m_directionValid;    // 0x28
	int m_lap;               // 0x2c
	int m_laps;              // 0x30
	float m_progress;        // 0x34
	unsigned int m_flags;    // 0x38
	int m_place;             // 0x3c
	cLapTimer* m_timer;      // 0x40
};

// Gate polygon of a checkpoint (0x94 bytes, copied whole from the description).
struct sCheckPointGate {
	int m_count;          // 0x00
	sVec3 m_verts[8];     // 0x04
	sVec3 m_unk0x64[2];   // 0x64
	sVec3 m_normal;       // 0x7c
	sVec3 m_centre;       // 0x88
};

// Description of a cCheckPoint: a cGeneralStatic description (model name at 0x5c) plus these.
struct sCheckPointDesc : public sObjectDesc {
	char m_unk0x60[0xdc - 0x60]; // 0x60
	int m_index;                 // 0xdc
	int m_next[4];               // 0xe0
	float m_weight[4];           // 0xf0
	float m_progress;            // 0x100
	sCheckPointGate m_gate;      // 0x104
	float m_radius;              // 0x198
};

// One checkpoint gate. Its parent object is the supervisor, which it registers with.
// SIZE 0x180
// VTABLE: LEGORACERS2 0x53617c cObject
// VTABLE: LEGORACERS2 0x53612c cUnk0x54
class cCheckPoint : public cGeneralStatic {
public:
	cCheckPoint(sCheckPointDesc* p_desc);

	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_004a2f10();
	void FUN_004a2fe0();

	int FUN_004bbb70(sRacerProgress* p_racer, float p_time, float* p_distSq);

	cCheckPointSupervisor* m_supervisor; // 0xb4
	int m_index;                         // 0xb8 1-based
	int m_next[4];                       // 0xbc next checkpoints (0 = none)
	float m_weight[4];                   // 0xcc
	float m_progress;                    // 0xdc
	sCheckPointGate m_gate;              // 0xe0
	float m_radius;                      // 0x174
	cModel* m_model;                     // 0x178
	cModel* m_activeModel;               // 0x17c
};

// Tracks up to 8 racers through the checkpoints; parent of the checkpoints. Its position fields
// hold the start checkpoint (x) and the checkpoint count (y).
// SIZE 0x368
// VTABLE: LEGORACERS2 0x5361d0
class cCheckPointSupervisor : public cObject {
public:
	cCheckPointSupervisor(sObjectDesc* p_desc);
	~cCheckPointSupervisor();

	virtual int VTable0x50() { return sizeof(*this); }

	void FUN_004a2f10();
	void FUN_004a2fe0();
	int VTable0x18(float p_time);

	sRacerProgress* FUN_inline_Find(cGeneralMobile* p_racer)
	{
		for (int i = 0; i < m_racerCount; i++) {
			if (m_racers[i].m_racer == p_racer) {
				return &m_racers[i];
			}
		}

		return 0;
	}

	void FUN_004bc160();
	void FUN_004bc580(cCheckPoint* p_checkPoint);
	sRacerProgress* FUN_004bc5a0(cGeneralMobile* p_racer, int p_human);
	void FUN_004bc690(cGeneralMobile* p_old, cGeneralMobile* p_new);
	void FUN_004bc700();
	void FUN_004bc760();
	float FUN_004bc7a0(int p_from, int p_to, float p_dist, int p_crossed);
	void FUN_004bc860();

	cLapTimerManager* m_lapTimer;    // 0x58
	int m_reset;                     // 0x5c
	int m_laps;                      // 0x60
	int m_loop;                      // 0x64
	int m_count;                     // 0x68
	cCheckPoint* m_checkPoints[50];  // 0x6c, indexed by checkpoint index - 1
	int m_start;                     // 0x134
	int m_racerCount;                // 0x138
	int m_humanCount;                // 0x13c
	sRacerProgress m_racers[8];      // 0x140
	int m_finished;                  // 0x360
	int m_unk0x364;                  // 0x364
};

// VTABLE: LEGORACERS2 0x536228
class cCheckPointSupervisorFactory : public cObjectFactory {
public:
	cCheckPointSupervisorFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
	int VTable0x08() { return 3; } // 0x4ba110 (shared)
	int VTable0x0c(int p_a, int p_b, int p_c, int p_d);
};

// VTABLE: LEGORACERS2 0x536238
class cCheckPointFactory : public cObjectFactory {
public:
	cCheckPointFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
	int VTable0x0c(int p_a, int p_b, int p_c, int p_d);
};

#endif // CHECKPOINT_H
