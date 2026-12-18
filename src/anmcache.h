#ifndef ANMCACHE_H
#define ANMCACHE_H

#include "maths.h"
#include "name.h"

// Reference-counted cache of loaded .bsa animation files ("ANIMBIN") (0x4f63a0 - 0x4f6820).
// One shared instance (cAnimHandler::m_pHandler, reference count cAnimHandler::m_ActiveHandlers), acquired by the animation
// master at 0x4c5230 and released at 0x4c52e0.

// First 0x20 bytes of a .bsa file.
struct sAnmHeader {
	int m_unk0x00[4];  // 0x00 "ANIMBIN" magic and version; never read
	short m_numFrames; // 0x10 UNSURE-NAME
	short m_flags;     // 0x12 bit 0: see sAnimLoaderEntry. UNSURE-NAME
	float m_frameRate; // 0x14 frames per second. UNSURE-NAME
	int m_numBones;    // 0x18 UNSURE-NAME
	float m_unk0x1c;   // 0x1c
};

// SIZE 0x148
struct sAnimLoaderEntry {
	char m_path[0x100]; // 0x000 directory
	String24 m_name;    // 0x100 file name without the ".bsa"
	int m_used;         // 0x118
	int m_refCount;     // 0x11c
	void* m_data;       // 0x120 everything after the header
	int m_flags;        // 0x124 bit 0: frames store root velocity, not position. UNSURE-NAME
	int m_numBones;     // 0x128 rotations per frame. UNSURE-NAME
	int m_numFrames;    // 0x12c UNSURE-NAME
	float m_length;     // 0x130 m_numFrames as a float, in frames. UNSURE-NAME
	int m_frameSize;    // 0x134 bytes per frame: two Vectors and the rotations. UNSURE-NAME
	float m_frameRate;  // 0x138 frames per second. UNSURE-NAME
	float m_frameTime;  // 0x13c 1 / m_frameRate. UNSURE-NAME
	float m_unk0x140;   // 0x140 header 0x1c; never read
	float m_duration;   // 0x144 seconds. UNSURE-NAME
};

// SIZE 0xa404
class cAnimHandler {
public:
	static int m_ActiveHandlers; // PS2 cAnimHandler::m_ActiveHandlers (0x6e4e98)
	static cAnimHandler* m_pHandler; // PS2 cAnimHandler::m_pHandler (0x6e4e9c)
	cAnimHandler();
	~cAnimHandler();

	static cAnimHandler* GetHandler(); // acquire the shared instance
	static void FreeHandler();       // release it

	int SetupAnimation(char* p_path, String24* p_name, int p_load); // find or add, returns the index or -1
	void ActivateAnim(int p_index);   // add a reference, loading the file on the first one
	void FreeAnim(int p_index);   // drop a reference, freeing the data on the last one

	int m_count;                // 0x000
	sAnimLoaderEntry m_entries[0x80];  // 0x004
};

// Pose produced by an animation track or by blending them.
// SIZE 0x20
struct sAnimFrame {
	float m_frame;      // 0x00 (the master's pose: unused) the track's current frame position
	Vector m_pos;       // 0x04
	Vector m_velocity;  // 0x10 root motion velocity. UNSURE-NAME
	Quaternion* m_rots; // 0x1c one per bone
};

// One animation track of the animation master (unit 0x4f6820 - 0x4f6dd0, animtrack.cpp).
// SIZE 0x34
class cAnimPlayer {
public:
	cAnimPlayer(int p_numBones); // 0x4f6840
	~cAnimPlayer();              // 0x4f68a0
	void Activate(sAnimLoaderEntry* p_anim, float p_a, float p_b); // start an animation
	void UpdateAnim(float p_dt, int p_flag);                   // advance
	void ResetAnim();

	int m_anim;       // 0x00 nonzero while playing
	sAnimLoaderEntry* m_entry; // 0x04 the animation being played
	int m_numBones;   // 0x08
	float m_speed;    // 0x0c
	float m_weight;   // 0x10
	sAnimFrame m_pose; // 0x14
};

#endif // ANMCACHE_H
