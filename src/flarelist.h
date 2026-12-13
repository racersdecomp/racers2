#ifndef FLARELIST_H
#define FLARELIST_H

#include "effectsmanager.h"

class cObject;

// Flare description passed to cEffectFlares::StartFlare (cFlare builds it inline).
// SIZE 0x1c
struct sFlareDesc {
	sFlareDesc()
	{
		m_attach = 0;
		m_color.m_value = 0xffffffff;
		m_size = 0.5f;
		m_texture = 0;
	}

	Vector m_pos;            // 0x00 position, or offset from m_attach
	cObject* m_attach;      // 0x0c object the flare follows (0: fixed position)
	union {
		struct {
			unsigned char m_b; // 0x10
			unsigned char m_g; // 0x11
			unsigned char m_r; // 0x12
			unsigned char m_a; // 0x13
		} m_bytes;
		unsigned int m_value;
	} m_color;              // 0x10
	float m_size;           // 0x14
	int m_texture;          // 0x18 index into cEffectFlares::m_textures
};

// One flare.
// SIZE 0x18
struct sFlareEntry {
	cParticle* m_node; // 0x00
	cObject* m_attach;        // 0x04
	Vector m_offset;           // 0x08
	unsigned int m_color;     // 0x14
};

// Placement of a model instance (cObject::m_unk0x48) as the flares read it.
struct sUnk0x48Placement {
	char m_unk0x00[0x8c]; // 0x00
	Quaternion m_rot;          // 0x8c
	Vector m_pos;          // 0x9c
};

// PS2 names the type; the enumerators are ours.
enum FlareEnum { tFlareBH = 0, tFlareLight = 1, tFlareFloaty = 2 }; // count: PS2 LoadFlareTexture cases 0..2, Initialise loops < 3, m_textures[3]

// Unit 0x476f10 - 0x4774d0: the list of up to 256 flares (cEffectsManager::m_unk0x84; cFlare and
// cFlareCircle objects add their flares here). Textures "bh_flare", "flares\light_flare" and
// "flares\floaty_flare". The name keeps the main checkout's provisional cEffectFlares.
// SIZE 0x1818
// VTABLE: LEGORACERS2 0x532cd8
class cEffectFlares : public cEffectRenderer {
public:
	cEffectFlares() : m_count(0) {}

	void Initialise();        // init
	int Update();         // VTable0x04: update
	void Render();        // VTable0x08: queue for drawing
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void RenderDirectly(void* p_a) {} // 0x403930 (shared empty function)
	void Shutdown();        // shut down

	void LoadFlareTexture(FlareEnum p_index, int p_load);  // load or release a texture
	int StartFlare(sFlareDesc& p_desc);        // add a flare, returns its handle or -1
	void StopFlare(int p_handle);             // remove a flare
	void SetBrightness(int p_handle, float p_alpha); // fade a flare
	void PositionFlareAtParent(sFlareEntry* p_entry);     // follow the attached object

	sFlareEntry m_entries[0x100]; // 0x0004
	int m_count;                  // 0x1804
	int m_textures[3];            // 0x1808
	int m_Checking;              // 0x1814
};

#endif // FLARELIST_H
