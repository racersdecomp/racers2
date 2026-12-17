#ifndef CHECKPOINT_H
#define CHECKPOINT_H

class cModel;

#include "generalmobile.h"

#include "generalstatic.h"
#include "maths.h"
#include "objectfactory.h"

#include <stdio.h>

class cLapTimer;
class cLapTimerManager;

// Unit 0x4bb9d0 - 0x4bcd88: race checkpoints (cCheckPoint) and the per-race supervisor that tracks
// each racer's progress through them (cCheckPointSupervisor), with their factories.

class cCheckPointSupervisor;

// Lap timers (cLapTimer, cLapTimerManager = "Lap Timer Manager"): laptimes.h.

// Debug line drawing (cRGBA, vizSetColour set colour, vizAddCylinder draw an arrow): visualise.h.

// Vector with the constructor cCheckPointObjectInfo's initialiser list needs (maths.h's Vector has none).

// Progress of one racer through the checkpoints, 0x44 bytes.
struct cCheckPointObjectInfo {
	cCheckPointObjectInfo(cGeneralMobile* p_racer = 0, int p_checkPoint = 0);
	~cCheckPointObjectInfo(); // 0x479030, the shared empty function

	void FUN_inline_UpdatePos() { m_lastPos = *m_racer->GetPos(); }
	const Vector& GetLastPos() const { return m_lastPos; }

	Vector* GetCPDir();
	// Progress fields read from other units (user decision 2026-12-10: accessors are reasonable even
	// without PS2 evidence; PS2 has no accessor symbols because it inlines fully). In-class inline
	// members of the class that owns the data.
	int GetLap() const { return m_lap; }
	float GetTotal() { return (float) GetLap() + m_progress; } // laps + lap fraction (op63, checkpoint.cpp's copy). UNSURE-NAME
	void FUN_inline_ResetFlags() { m_flags = 0; }
	int GetNumLaps() const { return m_laps; }
	int GetRacePosition() const { return m_place; }
	unsigned int GetStateFlags() const { return m_flags; }
	void ResetInfo();
	void IncrementLap(int p_laps, int p_loop);

	cGeneralMobile* m_racer; // 0x00
	Vector m_lastPos;         // 0x04
	int CurrentCPIndex;        // 0x10 last checkpoint passed
	int NearestCPIndex;    // 0x14 nearest next checkpoint
	float m_distance;        // 0x18 to the next checkpoint
	Vector m_direction;   // 0x1c to the next checkpoint
	int NearestCPDirNormalised;    // 0x28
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
	Vector m_verts[8];     // 0x04
	Vector m_unk0x64[2];   // 0x64
	Vector m_normal;       // 0x7c
	Vector m_centre;       // 0x88
};

// Description of a cCheckPoint: a cGeneralStatic description (model name at 0x5c) plus these.
struct sInitCheckPoint : public sInitGeneralStatic {
	int m_index;                 // 0xdc
	int m_next[4];               // 0xe0
	float m_weight[4];           // 0xf0
	float m_progress;            // 0x100
	sCheckPointGate m_gate;      // 0x104
	float m_radius;              // 0x198
};

// The grown (0xfc) init data of ConvertInitDataToNewFormat: the 0x3c-byte old form followed by 8 names.
struct sCheckPointGrownDesc : public sInitCObject {
	char m_unk0x34[8];    // 0x34 UNSURE-LAYOUT: the rest of the 0x3c-byte old form
	String24 m_names[8]; // 0x3c
};

// One checkpoint gate. Its parent object is the supervisor, which it registers with.
// SIZE 0x180
// VTABLE: LEGORACERS2 0x53617c cObject
// VTABLE: LEGORACERS2 0x53612c cAtomPhysics
class cCheckPoint : public cGeneralStatic {
public:
	cCheckPoint(sInitCheckPoint& p_desc);

	Vector& GetGateCentre() { return m_gate.m_centre; }
	Vector& GetGateNormal() { return m_gate.m_normal; }
	float GetRadius() const { return m_radius; }

	virtual int GetObjectSize();

	void InitialiseObject();
	void ShutDownObject();

	int DoObjectToCPCheck(const cCheckPointObjectInfo* p_racer, float p_time, float& p_distSq);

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
// Description of the supervisor: the start checkpoint and the checkpoint count. UNSURE-NAME
struct sInitCheckPointSupervisor : public sInitCObject {
	int m_start; // 0x34
	int m_count; // 0x38
};

// SIZE 0x368
// VTABLE: LEGORACERS2 0x5361d0
class cCheckPointSupervisor : public cObject {
public:
	static int VisualisationOn; // PS2 cCheckPointSupervisor::VisualisationOn (0x67a068)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cCheckPointSupervisor(sInitCheckPointSupervisor& p_desc);
	~cCheckPointSupervisor();

	// FUNCTION: LEGORACERS2 0x4bbff0
	virtual int GetObjectSize() { return sizeof(*this); }

	void InitialiseObject();
	void ShutDownObject();
	int UpdateObject(float p_time); // VTable0x18

	cCheckPointObjectInfo* FUN_inline_Find(cGeneralMobile* p_racer)
	{
		for (int i = 0; i < m_racerCount; i++) {
			if (m_racers[i].m_racer == p_racer) {
				return &m_racers[i];
			}
		}

		return 0;
	}

	void ResetCheckPointSystem();
	void RegisterCheckPoint(cCheckPoint* p_checkPoint);
	cCheckPointObjectInfo* RegisterObject(cGeneralMobile* p_racer, int p_human);
	void ChangeRegisteredObject(cGeneralMobile* p_old, cGeneralMobile* p_new);
	void ResetTimers();
	void StartTimers();
	float CalculateLapLinePos(int p_from, int p_to, float p_dist, int p_crossed);
	void VisualiseCPLinks();

	cLapTimerManager* m_lapTimer;    // 0x58
	int m_reset;                     // 0x5c
	int m_laps;                      // 0x60
	int m_loop;                      // 0x64
	int m_count;                     // 0x68
	cCheckPoint* m_checkPoints[50];  // 0x6c, indexed by checkpoint index - 1
	int m_start;                     // 0x134
	int m_racerCount;                // 0x138
	int m_humanCount;                // 0x13c
	cCheckPointObjectInfo m_racers[8];      // 0x140
	int m_finished;                  // 0x360
	int m_unk0x364;                  // 0x364
	void UnRegisterObject(cGeneralMobile*); // PS2 (no PC body; return type assumed)
};

// VTABLE: LEGORACERS2 0x536228
class cRegisterCheckPointSupervisor : public cObjectFactory {
public:
	cRegisterCheckPointSupervisor(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4bcc40
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		return new cCheckPointSupervisor(*(sInitCheckPointSupervisor*) p_desc);
	}
	// FUNCTION: LEGORACERS2 0x4ba110 FOLDED
	int GetVersionNum() { return 3; } // 0x4ba110 (shared)
	// FUNCTION: LEGORACERS2 0x4bcc70
	int ConvertInitDataToNewFormat(void* p_buffer, unsigned int& p_size, int p_c, unsigned int p_bufferSize)
	{
		if (p_c < 2) {
			sObjectDesc* desc = (sObjectDesc*) p_buffer;
			sprintf(desc->m_name.m_name, "CP Supervisor %i", desc->m_flags.LayerNumber);
			return 1;
		}

		return 0;
	}
};

// VTABLE: LEGORACERS2 0x536238
class cRegisterCheckPoint : public cObjectFactory {
public:
	cRegisterCheckPoint(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4bcce0
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		return new cCheckPoint(*(sInitCheckPoint*) p_desc);
	}
	// FUNCTION: LEGORACERS2 0x4bcd10
	int ConvertInitDataToNewFormat(void* p_buffer, unsigned int& p_size, int p_c, unsigned int p_bufferSize)
	{
		if (p_c || p_size != 0x3c || p_bufferSize < 0xfc) {
			return 0;
		}

		String24* names = ((sCheckPointGrownDesc*) p_buffer)->m_names;
		for (int i = 0; i < 8; i++) {
			names[i] = String24();
		}

		p_size = 0xfc;
		return 1;
	}
};

#include "secondaryfxmanager.h"
inline cCheckPointObjectInfo::~cCheckPointObjectInfo()
{
	((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::Render();
}

extern cObjectFactory* pRegisterCheckPoint;
extern cObjectFactory* pRegisterCheckPointSupervisor;

extern cRegisterCheckPointSupervisor g_checkPointSupervisorFactory;
extern cRegisterCheckPoint g_checkPointFactory;

#endif // CHECKPOINT_H
