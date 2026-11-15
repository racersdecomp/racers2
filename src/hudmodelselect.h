#ifndef HUDMODELSELECT_H
#define HUDMODELSELECT_H

#include "hudwidget.h"

// Widget (0x1c8 bytes) that shows one of up to 80 models in its own small 3D view (a camera, a
// scene with an ambient colour and two directional lights) and steps through them with the
// controls. The name is a guess.
// VTABLE: LEGORACERS2 0x530640
class cHudModelSelect : public cHudWidget {
public:
	cHudModelSelect();                                           // 0x42b690

	virtual void VTable0x00();                                 // 0x42bb90 slot 0
	virtual void VTable0x04(sFont* p_font);                          // 0x42b710 slot 1
	virtual void VTable0x08();                                 // 0x42b770 slot 2
	virtual void VTable0x0c();                                 // 0x42baa0 slot 3
	virtual int VTable0x10(int* p_out, sInputDeviceRecord* p_a);               // 0x42b990 slot 4
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);           // 0x42bb00 slot 5

	void FUN_0042b7c0(int p_id, sHudVec2* p_pos, float p_scale, int p_flag, int p_build, int p_wrap);
	void FUN_0042b900(sHudModel* p_model);
	void FUN_0042b920(int p_index);
	int FUN_0042bc90(sHudModel** p_out);
	void FUN_0042bcb0();
	void FUN_0042bea0();
	void FUN_0042bf00(sHudVec2* p_pos, sHudVec2* p_size);

	int m_unk0x48;                    // 0x48
	sHudModel* m_models[80];          // 0x4c
	int m_count;                      // 0x18c
	int m_current;                    // 0x190
	cHudCamera* m_camera;    // 0x194
	int m_cameraHandle;               // 0x198
	cHudView* m_view;                 // 0x19c
	cHudScene* m_scene;      // 0x1a0
	int m_sceneHandle;                // 0x1a4
	cHudLight* m_lights[2];  // 0x1a8
	int m_lightHandles[2];            // 0x1b0
	sHudVec2 m_size;                  // 0x1b8
	sHudVec2 m_pos;                   // 0x1c0
};

#endif // HUDMODELSELECT_H
