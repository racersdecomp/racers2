#ifndef HUDICONSELECT_H
#define HUDICONSELECT_H

#include "hudwidget.h"

// One entry of cHudIconSelect: four values, copied by value.
// SIZE 0x10
struct sHudIconEntry {
	sHudIconEntry() : m_unk0x00(0), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0) {}

	int m_unk0x00; // 0x00
	int m_unk0x04; // 0x04
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c
};

// Widget (0x12c bytes) that shows one of up to 10 entries through a sprite and its own small 3D
// view, like cHudModelSelect (hudmodelselect.h). The name is a guess.
// VTABLE: LEGORACERS2 0x530670
class cHudIconSelect : public cHudWidget {
public:
	cHudIconSelect();                                            // 0x42c410

	virtual void VTable0x00();                                 // 0x42c910 slot 0
	virtual void VTable0x04(sFont* p_font) { m_font = p_font; }      // 0x416b80 slot 1 (inline)
	virtual void VTable0x08();                                 // 0x42c4b0 slot 2
	virtual void VTable0x0c();                                 // 0x42c7a0 slot 3
	virtual int VTable0x10(int* p_out, sInputDeviceRecord* p_a);               // 0x42c6d0 slot 4
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);           // 0x42c880 slot 5

	void FUN_0042c510(int p_id, sHudVec2* p_pos, float p_scale, int p_flag, int p_build, int p_wrap);
	void FUN_0042c670(sHudIconEntry* p_entry);
	void FUN_0042c6b0(int p_index);
	void FUN_0042c810(int p_index);
	int FUN_0042ca10(sHudIconEntry* p_out);
	void FUN_0042ca50();
	void FUN_0042cc40();
	void FUN_0042cca0(sHudVec2* p_pos, sHudVec2* p_size);

	int m_unk0x48;                    // 0x48
	sHudIconEntry m_entries[10];      // 0x4c
	int m_count;                      // 0xec
	int m_current;                    // 0xf0
	cHudCamera* m_camera;    // 0xf4
	int m_cameraHandle;               // 0xf8
	cHudSprite* m_sprite;    // 0xfc
	int m_spriteHandle;               // 0x100
	cHudScene* m_scene;      // 0x104
	int m_sceneHandle;                // 0x108
	cHudLight* m_lights[2];  // 0x10c
	int m_lightHandles[2];            // 0x114
	sHudVec2 m_size;                  // 0x11c
	sHudVec2 m_pos;                   // 0x124
};

#endif // HUDICONSELECT_H
