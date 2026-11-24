#include "speedconv.h"
#include "modelinstance.h"
#include "objectlist.h"

#include "app.h"
#include "camera.h"
#include "display.h"
#include "mousecursor.h"
#include "model.h"
#include "occlusion.h"
#include "overlay.h"
#include "profile.h"
#include "skybox.h"
#include "stubs.h"
#include "objflags.h"

// Object drawing: cObject's model instance and the per-frame draw of the object list.
// The unit's maths.h 2 pi initialiser is at 0x4aa3f0 / 0x4aa400 (compiler-generated); it ends
// before the debug output unit at 0x4ab280.

// Defined in objectlist.cpp.
extern cObject** g_objectList;
extern int g_objectCount;
extern int g_physicalCount;
extern cObject** g_physicalList;

// Physical part of an object (cUnk0x54 in stubs.h), with the slot types used here.
class cUnk0x54View {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual Vector* VTable0x14() = 0; // position
	virtual void VTable0x18() = 0;
	virtual Quaternion* VTable0x1c() = 0; // rotation
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44(Vector* p_pos, Quaternion* p_rot) = 0; // previous position and rotation
};

// cOcclusionDeterminer, g_unk0x67bafc: camera.h.

// Category 3 objects (racers?) have this field.
struct sUnk0x1cc {
	char m_unk0x00[0x1cc]; // 0x00
	int m_unk0x1cc;        // 0x1cc
};

// FUNCTION: LEGORACERS2 0x4aa410
void cObject::CreateRenderObject(char* p_a, float* p_b, float* p_c, int p_d)
{
	m_unk0x48 = new cRenderObject(this, *(sFileName*) p_a, *(Vector*) p_b, *(Quaternion*) p_c, p_d);
}

// FUNCTION: LEGORACERS2 0x4aa530
void cObject::DeleteRenderObject()
{
	if (m_unk0x48) {
		delete m_unk0x48;
	}
}

static inline float FUN_inline_Radius(const cObject* p_object)
{
	return p_object->m_unk0x50;
}

static inline int FUN_inline_InFrustum(cCamera* p_camera, const Vector* p_pos, float p_radius)
{
	return p_camera->m_unk0x270[0].IsSphereInside(p_pos, p_radius);
}

// FUNCTION: LEGORACERS2 0x4aa540
int cObject::IsVisible()
{
	float dist = gpCurrentCamera->GetZOrder(&m_unk0x48->m_pos);
	m_unk0x48->m_dist = dist;

	if (FUN_inline_Radius(this) + dist <= 0.1f) {
		return 0;
	}

	float d = dist - FUN_inline_Radius(this);
	if (!(d < cRenderObject::g_unk0x549c7c * m_unk0x48->m_far)) {
		return 0;
	}

	if (!FUN_inline_InFrustum(gpCurrentCamera, &m_unk0x48->m_pos, FUN_inline_Radius(this))) {
		return 0;
	}

	cOcclusionDeterminer* map = g_unk0x67bafc;
	if (map) {
		VTable0x4c((int) map);
		int row = (char) m_unk0x4c;
		if (row >= 0 && ((map->m_unk0xb0[row].m_cells[(short) m_unk0x4e] >> m_unk0x4d) & 3) == 2) {
			return 0;
		}
	}

	sModelBounds* bounds = m_unk0x48->m_bounds;
	if (bounds) {
		if (!FUN_inline_InFrustum(gpCurrentCamera, &bounds->m_centre, bounds->m_radius)) {
			return 0;
		}

		if (!bounds->m_unk0x60) {
			int outside = -1;
			for (Vector* corner = bounds->m_corners; corner != (Vector*) &bounds->m_unk0x60; corner++) {
				outside &= gpCurrentCamera->m_unk0x270[0].FUN_inline_Outcode(corner);
			}

			if (outside) {
				return 0;
			}
		}
	}

	if (cRenderObject::g_unk0x549c7c * m_unk0x48->m_near >= d) {
		m_unk0x48->m_fade = 0;
	}
	else {
		m_unk0x48->m_fade = (d - m_unk0x48->m_near) * m_unk0x48->m_unk0xc4;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4aa730
int sCameraFrustum::IsSphereInside(const Vector* p_pos, float p_radius)
{
	p_radius = -p_radius;
	for (Vector* normal = m_normals; normal < m_normalsEnd; normal++) {
		Vector* point = normal + 6;
		float nx = normal->m_x;
		if ((p_pos->m_z - point->m_z) * normal->m_z +
				((p_pos->m_y - point->m_y) * normal->m_y + (p_pos->m_x - point->m_x) * nx) <=
			p_radius) {
			return 0;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4aa790
void cObject::Render()
{
	if (m_unk0x48 && IsVisible()) {
		m_unk0x48->Render();
	}
}

// FUNCTION: LEGORACERS2 0x4aa7b0
void cObjectList::MoveRenderObjectsToSubFrame(float p_dt)
{
	Vector pos;
	Vector lerpPos;
	Quaternion rot;
	Quaternion lerpRot;
	int still = 0;

	if (p_dt == 0.0f) {
		still = 1;
	}

	cObject** list = g_physicalList;
	unsigned int count = g_physicalCount;

	for (unsigned int i = 0; i < count; i++, list++) {
		cObject* object = *list;
		cUnk0x54View* phys = (cUnk0x54View*) object->m_unk0x54;

		if (phys && !(((object->m_flags >> 1) & 8) | (object->m_flags & 8))) {
			phys->VTable0x44(&pos, &rot);

			if (object->m_flags & 0x2000000) {
				FUN_inline_ClearFlag(&object->m_flags, 0x2000000);

				object->StoreSubFrameState((int) phys->VTable0x14(), (int) phys->VTable0x1c());
				phys->VTable0x40();
			}
			else if (still) {
				object->StoreSubFrameState((int) phys->VTable0x14(), (int) phys->VTable0x1c());
			}
			else {
				lerpPos.LinearInterpolation(pos, *phys->VTable0x14(), p_dt);
				lerpRot.LinearInterpolatation(rot, *phys->VTable0x1c(), p_dt);
				object->StoreSubFrameState((int) &lerpPos, (int) &lerpRot);
			}
		}
	}
}

// The display gpRenderer.
#define RENDER_DISPLAY ((cDisplay*) gpRenderer)

// Resets the draw state, flushes one of the render group caches and restores the state.
static inline void FUN_inline_FlushCache(int p_index)
{
	cDisplay* display = RENDER_DISPLAY;
	display->VTable0x124(0);
	display->m_unk0x4c8 = 0;
	display->m_unk0x4cc = 0;
	display->m_caches[p_index]->VTable0x04();
	if (display->m_unk0x4c8 != 0) {
		display->VTable0x124(0xe);
	}
}

// Sets the same sampler mode on texture stages 2, 1 and 0.
static inline void FUN_inline_SetSamplers(int p_mode, int p_value)
{
	RENDER_DISPLAY->VTable0x094(2, p_mode, p_value);
	RENDER_DISPLAY->VTable0x094(1, p_mode, p_value);
	RENDER_DISPLAY->VTable0x094(0, p_mode, p_value);
}

// Debug display of the application (cApplication::VTable0x34): a column of 32 bars down the left edge
// (VTable0x094 selects the sampler states per bar) and a ring of colour bars over the view.
// REAL BUG fixed (b131): the bars' y extents go to m_rect[0].m_y / m_rect[1].m_y (we wrote the clip x).
static inline void FUN_DrawDebugBars()
{
	int i;
	int j;
	sOverlaySpriteDesc quad;
	sModelMeshLayers state;
	sSpriteTexEntry texture;

	state.FUN_inline_Reset(1);
	state.FUN_inline_AddLayer(0, -1, 0, 0);
	texture.m_texture = -1;
	sVec2 hi(1.0f, 1.0f);
	sVec2 lo(0.0f, 0.0f);
	texture.m_uv[0] = lo;
	texture.m_uv[1] = hi;
	*(sSpriteTexEntry*) &quad.m_mat.m_texture = texture;
	quad.m_unk0x44 = 0;
	quad.m_mat.m_color = 0xffffffff;

	RENDER_DISPLAY->VTable0x098(0);
	for (i = 0; i < 32; i++) {
		quad.m_rect[0] = sVec2(0.0f, (float) i * 0.03125f);
		quad.m_rect[1] = sVec2(0.02349624f, (float) (i + 1) * 0.03125f);
		FUN_inline_SetSamplers(2, i);
		RENDER_DISPLAY->VTable0x0f4(&quad, (sTexSet*) &state);
	}

	FUN_inline_SetSamplers(0, i);

	quad.m_rect[0] = sVec2(0.0f, 0.0f);
	quad.m_rect[1] = sVec2(1.0f, 1.0f);
	RENDER_DISPLAY->VTable0x124(0xb);
	for (j = 0x90; j < 400; j += 8) {
		unsigned char scratch[4];
		unsigned char* colour = g_renderer->FUN_004be460(scratch, j % 0x168, 0x3ff, 0x3ff);
		quad.m_mat.m_color = *(unsigned int*) colour;
		RENDER_DISPLAY->VTable0x0f4(&quad, (sTexSet*) &state);
		RENDER_DISPLAY->VTable0x124(0xc);
	}

	RENDER_DISPLAY->VTable0x124(0xd);
	RENDER_DISPLAY->VTable0x098(1);
}

// Draws all objects ("Begin Rendering", "Rendering Time"). The scene is drawn once per camera
// (category 3 objects): the three render group caches are cleared, the sky box (category 2 objects)
// is placed at the camera, the first drawable object is drawn alone (when the display asks for it),
// then all of them, and the caches are flushed in three passes before the camera's overlay layers
// are drawn. With the debug flag of the application on, a strip of 32 and a ring of colour bars is
// drawn over the view (FUN_DrawDebugBars, inlined here as in the original).
// FUNCTION: LEGORACERS2 0x4aa8e0
void cObjectList::RenderAllObjects(float p_dt)
{
	unsigned int i;
	unsigned int idx;
	unsigned int first;
	int canRender;
	int begin;
	int timer;
	int finish;

	if (cObject::ObjectsNeedOccluding != 0) {
		cOcclusionDeterminer* map = g_unk0x67bafc;
		if (map != 0) {
			for (i = 0; i < g_objectCount; i++) {
				g_objectList[i]->VTable0x48((int) map);
			}
		}

		cObject::ObjectsNeedOccluding = 0;
	}

	begin = TimeBar_Start(String24("Begin Rendering"));
	canRender = RENDER_DISPLAY->VTable0x00c();
	TimeBar_Stop(begin);
	timer = TimeBar_Start(String24("Rendering Time"));
	MoveRenderObjectsToSubFrame(p_dt);

	if (canRender == 1) {
		first = -1;
		for (idx = 0; idx < g_objectCount; idx++) {
			cObject* object = g_objectList[idx];

			// match-only: volatile keeps the original's second read of the type id (as 0x4ab1c0; 81.7 -> 85.6)
			if ((int) (*(volatile unsigned int*) &object->m_type.m_id & 0xffffff00) < 0x300) {
				continue;
			}

			if ((int) (*(volatile unsigned int*) &object->m_type.m_id & 0xffffff00) != 0x300) {
				break;
			}

			cCamera* camera = (cCamera*) object;
			if (camera->m_unk0x1c0 == 0 || (camera->m_flags & 1)) {
				continue;
			}

			if (first == -1) {
				first = idx;
			}

			camera->Use();
			if (camera->m_unk0x1cc != 0) {
				int j;
				int drawn;
				cObject** list;
				cObject** end;

				cDisplay* display = RENDER_DISPLAY;
				for (j = 0; j < 3; j++) {
					display->m_caches[j]->FUN_004bd710();
				}

				for (j = 0; j < g_objectCount; j++) {
					int category = (int) g_objectList[j]->m_type.m_id >> 8;
					if (category > 2) {
						break;
					}

					if (category == 2) {
						((cSkyBox*) g_objectList[j])->FUN_004e9390((int) &camera->m_pos);
					}
				}

				drawn = 0;
				int count = g_objectCount;
				if (RENDER_DISPLAY->VTable0x0a8()) {
					cObject* firstObject;
					for (; drawn < count; drawn++) {
						firstObject = g_objectList[drawn];
						if (!(((firstObject->m_flags >> 1) & 8) | (firstObject->m_flags & 8)) && firstObject->m_unk0x48 != 0) {
							break;
						}
					}

					RENDER_DISPLAY->VTable0x0a0();
					RENDER_DISPLAY->VTable0x088(1);
					RENDER_DISPLAY->VTable0x090(7);
					RENDER_DISPLAY->VTable0x094(2, 1, 0);
					firstObject->Render();
					FUN_inline_FlushCache(1);
					RENDER_DISPLAY->VTable0x088(0);
					RENDER_DISPLAY->VTable0x098(1);
					drawn++;
				}

				if (GetApp()->VTable0x34()) {
					RENDER_DISPLAY->VTable0x088(1);
					RENDER_DISPLAY->VTable0x090(7);
					RENDER_DISPLAY->VTable0x094(2, 6, 0);
					RENDER_DISPLAY->VTable0x094(1, 6, 0);
				}

				list = &g_objectList[drawn];
				end = &g_objectList[count];
				do {
					cObject* drawable = *list;
					if (!(((drawable->m_flags >> 1) & 8) | (drawable->m_flags & 8))) {
						drawable->Render();
					}

					list++;
				} while (list != end);

				FUN_inline_FlushCache(1);
				RENDER_DISPLAY->VTable0x014();
				FUN_inline_FlushCache(2);
				RENDER_DISPLAY->VTable0x014();
				FUN_inline_FlushCache(0);
			}
			else {
				if (GetApp()->VTable0x34()) {
					RENDER_DISPLAY->VTable0x088(1);
					RENDER_DISPLAY->VTable0x090(7);
					RENDER_DISPLAY->VTable0x094(2, 6, 0);
					RENDER_DISPLAY->VTable0x094(1, 6, 0);
				}
			}

			RENDER_DISPLAY->VTable0x018();
			if (camera->m_unk0x1c8 != -1) {
				g_overlayManager.RenderOverlay(0);
			}

			if (GetApp()->VTable0x34()) {
				FUN_DrawDebugBars();
			}
		}

		for (idx = first; idx < g_objectCount; idx++) {
			cObject* object = g_objectList[idx];
			if ((object->m_type.m_id & 0xffffff00) != 0x300) {
				break;
			}

			cCamera* camera = (cCamera*) object;
			if (camera->m_unk0x1c0 != 0 && !(camera->m_flags & 1)) {
				camera->Use();
				if (camera->m_unk0x1c8 != -1) {
					g_overlayManager.RenderOverlay(1);
				}
			}
		}
	}

	TimeBar_Stop(timer);
	finish = TimeBar_Start(String24("Finish Rendering"));
	if (canRender == 1) {
		RENDER_DISPLAY->VTable0x010();
	}

	RENDER_DISPLAY->VTable0x024();
	if (!RENDER_DISPLAY->VTable0x0a8()) {
		RENDER_DISPLAY->VTable0x020(7);
	}

	TimeBar_Stop(finish);
	FUN_004e8830();
}

// FUNCTION: LEGORACERS2 0x4ab1c0
int cObjectList::GetNumWorldCameras()
{
	int n = 0;

	for (unsigned int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];

		// match-only: volatile keeps the original's second read of the type id (VC6 otherwise CSEs it);
		// helper / signedness / copy forms all CSE (workers/b83.md)
		if ((int) (*(volatile unsigned int*) &object->m_type.m_id & 0xffffff00) < 0x300) {
			continue;
		}

		if ((int) (*(volatile unsigned int*) &object->m_type.m_id & 0xffffff00) != 0x300) {
			break;
		}

		if (!(object->m_flags & 1) && ((sUnk0x1cc*) object)->m_unk0x1cc) {
			n++;
		}
	}

	return n;
}

// FUNCTION: LEGORACERS2 0x4ab220
cObject* cObjectList::GetWorldCamera(int p_index)
{
	int n = 0;

	for (unsigned int i = 0; i < g_objectCount; i++) {
		cObject* object = g_objectList[i];

		// match-only: volatile keeps the original's second read of the type id (as 0x4ab1c0)
		if ((int) (*(volatile unsigned int*) &object->m_type.m_id & 0xffffff00) < 0x300) {
			continue;
		}

		if ((int) (*(volatile unsigned int*) &object->m_type.m_id & 0xffffff00) != 0x300) {
			break;
		}

		if (!(object->m_flags & 1) && ((sUnk0x1cc*) object)->m_unk0x1cc) {
			if (n == p_index) {
				return object;
			}

			n++;
		}
	}

	return 0;
}
