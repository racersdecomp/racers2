#ifndef HUDMODELSELECT_H
#define HUDMODELSELECT_H

struct sBrickCreationWrapper;
class cCarDisplay;
class cAmbientLight;
class cDirectionalLight;

#include "hudwidget.h"
#include "vec2.h"

// Widget (0x1c8 bytes) that shows one of up to 80 models in its own small 3D view (a camera, a
// scene with an ambient colour and two directional lights) and steps through them with the
// controls. The name is a guess.
// VTABLE: LEGORACERS2 0x530640
class cCarSelect : public cHudWidget {
public:
	cCarSelect();                                           // 0x42b690

	virtual void FindMenuItemBounds();                                 // 0x42bb90 slot 0
	virtual void Initialise(cFont* p_font);                          // 0x42b710 slot 1
	virtual void ShutDown();                                 // 0x42b770 slot 2
	virtual void End();                                 // 0x42baa0 slot 3
	virtual int Update(int& p_out, const sEdgeControlData& p_a);               // 0x42b990 slot 4
	virtual void SetClipWindow(const sPoint& p_min, const sPoint& p_max);           // 0x42bb00 slot 5

	void Begin(int p_id, const sPoint& p_pos, float p_scale, int p_flag, int p_build, int p_wrap);
	void AddCar(sBrickCreationWrapper* p_model);
	void SetCurrCar(int p_index);
	int GetCCData(sBrickCreationWrapper*& p_out);
	void SetUpLights();
	void RemoveLights();
	void SetUpViewPort(const sPoint& p_pos, const sPoint& p_size);

	int m_unk0x48;                    // 0x48
	sBrickCreationWrapper* m_models[80];      // 0x4c
	int m_count;                      // 0x18c
	int m_current;                    // 0x190
	cCamera* m_camera;      // 0x194
	int m_cameraHandle;               // 0x198
	cCarDisplay* m_view;              // 0x19c
	cAmbientLight* m_scene;  // 0x1a0
	int m_sceneHandle;                // 0x1a4
	cDirectionalLight* m_lights[2]; // 0x1a8
	int m_lightHandles[2];            // 0x1b0
	sPoint m_size;                  // 0x1b8
	sPoint m_pos;                   // 0x1c0
};

#endif // HUDMODELSELECT_H
