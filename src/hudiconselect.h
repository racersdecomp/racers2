#ifndef HUDICONSELECT_H
#define HUDICONSELECT_H

class cAmbientLight;
class cDirectionalLight;

#include "hudwidget.h"
#include "vec2.h"

class cLegoMiniFig; // minifig.h

// One entry of cMiniFigSelect: four values, copied by value.
// SIZE 0x10
struct sHudIconEntry {
	sHudIconEntry() : m_unk0x00(0), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0) {}

	int m_unk0x00; // 0x00
	int m_unk0x04; // 0x04
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c
};

// Widget (0x12c bytes) that shows one of up to 10 entries through a sprite and its own small 3D
// view, like cCarSelect (hudmodelselect.h). The name is a guess.
// VTABLE: LEGORACERS2 0x530670
class cMiniFigSelect : public cHudWidget {
public:
	cMiniFigSelect();                                            // 0x42c410

	virtual void FindMenuItemBounds();                                 // 0x42c910 slot 0
	virtual void Initialise(cFont* p_font); // slot 1: out of line (PS2)
	virtual void ShutDown();                                 // 0x42c4b0 slot 2
	virtual void End();                                 // 0x42c7a0 slot 3
	virtual int Update(int& p_out, const sEdgeControlData& p_a);               // 0x42c6d0 slot 4
	virtual void SetClipWindow(const sVec2& p_min, const sVec2& p_max);           // 0x42c880 slot 5

	void Begin(int p_id, const sVec2& p_pos, float p_scale, int p_flag, int p_build, int p_wrap);
	void AddMiniFig(const sHudIconEntry& p_entry);
	void SetCurrMiniFig(int p_index);
	void FUN_0042c810(int p_index);
	int GetMiniFigInfo(sHudIconEntry& p_out);
	void SetUpLights();
	void RemoveLights();
	void SetUpViewPort(const sVec2& p_pos, const sVec2& p_size);

	int m_unk0x48;                    // 0x48
	sHudIconEntry m_entries[10];      // 0x4c
	int m_count;                      // 0xec
	int m_current;                    // 0xf0
	cCamera* m_camera;      // 0xf4
	int m_cameraHandle;               // 0xf8
	cLegoMiniFig* m_sprite;  // 0xfc
	int m_spriteHandle;               // 0x100
	cAmbientLight* m_scene;  // 0x104
	int m_sceneHandle;                // 0x108
	cDirectionalLight* m_lights[2]; // 0x10c
	int m_lightHandles[2];            // 0x114
	sVec2 m_size;                  // 0x11c
	sVec2 m_pos;                   // 0x124
	void PickMiniFigParts(int); // PS2 (no PC body; return type assumed)
};

#endif // HUDICONSELECT_H
