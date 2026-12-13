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
#include "visualise.h"
#include "objflags.h"
#include "bgra.h"

// Object drawing: cObject's model instance and the per-frame draw of the object list.
// The unit's maths.h 2 pi initialiser is at 0x4aa3f0 / 0x4aa400 (compiler-generated); it ends
// before the debug output unit at 0x4ab280.

// Defined in objectlist.cpp.

// Physical part of an object (cAtomPhysics in stubs.h), with the slot types used here.
class cUnk0x54View {
public:
	virtual void IsMobile() = 0;
	virtual void GetPhysicsGroup() = 0;
	virtual void CanBePutToSleep() = 0;
	virtual void GetSurfacePropsAtPos() = 0;
	virtual void CollisionEffectCallBack() = 0;
	virtual Vector* GetPos() = 0; // position
	virtual void GetMatrix() = 0;
	virtual Quaternion* GetRot() = 0; // rotation
	virtual void SetPos() = 0;
	virtual void SetRot() = 0;
	virtual void GetpParentPhysics() = 0;
	virtual void UpdatePhysics() = 0;
	virtual void PreparePhysics() = 0;
	virtual void PreventCollisionImpulse() = 0;
	virtual void StoreSpecialContact() = 0;
	virtual void CollisionCallBack() = 0;
	virtual void StoreOldPQ() = 0;
	virtual void GetOldPQ(Vector* p_pos, Quaternion* p_rot) = 0; // previous position and rotation
};

// cOcclusionDeterminer, cOcclusionDeterminer::pOcclusionDeter: camera.h.

// Category 3 objects (racers?) have this field.
struct sUnk0x1cc {
	char m_unk0x00[0x1cc]; // 0x00
	int m_unk0x1cc;        // 0x1cc
};

// FUNCTION: LEGORACERS2 0x4aa410
void cObject::CreateRenderObject(const sFileName& p_a, const Vector* p_b, const Quaternion* p_c, int p_d)
{
	m_pRenderObject = new cRenderObject(this, p_a, p_b, p_c, p_d);
}

// FUNCTION: LEGORACERS2 0x4aa530
void cObject::DeleteRenderObject()
{
	if (m_pRenderObject) {
		delete m_pRenderObject;
	}
}

static inline float FUN_inline_Radius(const cObject* p_object)
{
	return p_object->m_radius;
}


// FUNCTION: LEGORACERS2 0x4aa540
int cObject::IsVisible()
{
	float dist = gpCurrentCamera->GetZOrder(&m_pRenderObject->m_pos);
	m_pRenderObject->m_dist = dist;

	if (FUN_inline_Radius(this) + dist <= 0.1f) {
		return 0;
	}

	float d = dist - FUN_inline_Radius(this);
	if (!(d < m_pRenderObject->GetFadeBack())) {
		return 0;
	}

	if (!gpCurrentCamera->FUN_inline_SphereVisible(&m_pRenderObject->m_pos, FUN_inline_Radius(this))) {
		return 0;
	}

	cOcclusionDeterminer* map = cOcclusionDeterminer::pOcclusionDeter;
	if (map) {
		RelinkToOcclusion((cOcclusionDeterminer*) map);
		int row = m_occlusion.m_layer;
		if (row >= 0 && ((map->m_unk0xb0[row].m_cells[m_occlusion.m_index] >> m_occlusion.m_bitShift) & 3) == 2) {
			return 0;
		}
	}

	sModelBounds* bounds = m_pRenderObject->m_bounds;
	if (bounds) {
		if (!gpCurrentCamera->FUN_inline_SphereVisible(&bounds->m_centre, bounds->m_radius)) {
			return 0;
		}

		if (!bounds->IsCircular()) {
			int outside = -1;
			for (Vector* corner = bounds->m_corners; corner != (Vector*) &bounds->m_unk0x60; corner++) {
				int outcode;
				gpCurrentCamera->m_transCullingPlanes.IsPointInside(corner, outcode);
				outside &= outcode;
			}

			if (outside) {
				return 0;
			}
		}
	}

	if (m_pRenderObject->GetFadeFront() >= d) {
		m_pRenderObject->SetFade(0);
	}
	else {
		m_pRenderObject->SetFade((d - m_pRenderObject->m_near) * m_pRenderObject->GetFadeScalar());
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4aa790
void cObject::Render()
{
	if (m_pRenderObject && IsVisible()) {
		m_pRenderObject->Render();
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

	cObject** list = MainpPhysicalList;
	unsigned int count = NumPhysicalObjects;

	for (unsigned int i = 0; i < count; i++, list++) {
		cObject* object = *list;
		cUnk0x54View* phys = (cUnk0x54View*) object->m_pPhysicsObject;

		if (phys && !(((object->m_flags.FUN_inline_Bits() >> 1) & 8) | (object->m_flags.FUN_inline_Bits() & 8))) {
			phys->GetOldPQ(&pos, &rot);

			if (object->m_flags.FUN_inline_Bits() & 0x2000000) {
				object->m_flags.FUN_inline_ClearFlag(0x2000000);

				object->StoreSubFrameState(*phys->GetPos(), *phys->GetRot());
				phys->StoreOldPQ();
			}
			else if (still) {
				object->StoreSubFrameState(*phys->GetPos(), *phys->GetRot());
			}
			else {
				lerpPos.LinearInterpolation(pos, *phys->GetPos(), p_dt);
				lerpRot.LinearInterpolatation(rot, *phys->GetRot(), p_dt);
				object->StoreSubFrameState(lerpPos, lerpRot);
			}
		}
	}
}


// Resets the draw state, flushes one of the render group caches and restores the state.
static inline void FUN_inline_FlushCache(int p_index)
{
	cRenderer* display = gpRenderer;
	display->SetRenderPipeline(tGenericRendering);
	display->m_lastRenderPipeState = tGenericRendering;
	display->m_pLastRenderObject = 0;
	display->m_caches[p_index]->Render();
	if (display->m_lastRenderPipeState != tGenericRendering) {
		display->SetRenderPipeline(tUndoLastPipelineState);
	}
}

// Sets the same sampler mode on texture stages 2, 1 and 0.
static inline void FUN_inline_SetSamplers(int p_mode, int p_value)
{
	gpRenderer->SetStencilWriteOp(2, p_mode, p_value);
	gpRenderer->SetStencilWriteOp(1, p_mode, p_value);
	gpRenderer->SetStencilWriteOp(0, p_mode, p_value);
}

// Draws all objects ("Begin Rendering", "Rendering Time"). The scene is drawn once per camera
// (category 3 objects): the three render group caches are cleared, the sky box (category 2 objects)
// is placed at the camera, the first drawable object is drawn alone (when the display asks for it),
// then all of them, and the caches are flushed in three passes before the camera's overlay layers
// are drawn. With the debug flag of the application on, a strip of 32 and a ring of colour bars is
// drawn over the view. The bars are written in this body, as the PS2 build shows (no helper): their IL is
// part of this function's size, and that inliner budget is what lets the quad's cTextureRect ctor expand (shp13).
// FUNCTION: LEGORACERS2 0x4aa8e0
void cObjectList::RenderAllObjects(float p_dt)
{
	unsigned int i;
	unsigned int idx;
	unsigned int first;
	int canRender;
	sTimeBarHandle* begin;
	sTimeBarHandle* timer;
	sTimeBarHandle* finish;

	if (cObject::ObjectsNeedOccluding != 0) {
		cOcclusionDeterminer* map = cOcclusionDeterminer::pOcclusionDeter;
		if (map != 0) {
			for (i = 0; i < NumOfWorldObjects; i++) {
				MainpObjectList[i]->LinkToOcclusion((cOcclusionDeterminer*) map);
			}
		}

		cObject::ObjectsNeedOccluding = 0;
	}

	begin = TimeBar_Start(String24("Begin Rendering"));
	canRender = gpRenderer->BeginRendering();
	TimeBar_Stop(begin);
	timer = TimeBar_Start(String24("Rendering Time"));
	MoveRenderObjectsToSubFrame(p_dt);

	if (canRender == 1) {
		first = -1;
		for (idx = 0; idx < NumOfWorldObjects; idx++) {
			if ((int) (MainpObjectList[idx]->m_type.m_id & 0xffffff00) < 0x300) {
				continue;
			}

			cObject* object = MainpObjectList[idx];
			if ((object->m_type.m_id & 0xffffff00) != 0x300) {
				break;
			}

			cCamera* camera = (cCamera*) object;
			if (camera->m_cameraIsActive == 0 || camera->m_flags.NeedsIniting) {
				continue;
			}

			if (first == -1) {
				first = idx;
			}

			camera->Use();
			if (camera->m_bViewObjects != 0) {
				int j;
				int drawn;
				cObject** list;
				cObject** end;

				cRenderer* display = gpRenderer;
				for (j = 0; j < 3; j++) {
					display->m_caches[j]->Clear();
				}

				for (j = 0; j < NumOfWorldObjects; j++) {
					int category = (int) MainpObjectList[j]->m_type.m_id >> 8;
					if (category > 2) {
						break;
					}

					if (category == 2) {
						((cSkyBox*) MainpObjectList[j])->SetPosition(camera->m_pos);
					}
				}

				drawn = 0;
				int count = NumOfWorldObjects;
				if (gpRenderer->SkyBoxClearsZBuffer()) {
					cObject* firstObject;
					for (; drawn < count; drawn++) {
						firstObject = MainpObjectList[drawn];
						if (!(((firstObject->m_flags.FUN_inline_Bits() >> 1) & 8) | (firstObject->m_flags.FUN_inline_Bits() & 8)) && firstObject->m_pRenderObject != 0) {
							break;
						}
					}

					gpRenderer->SetZBufferWriteOnly();
					gpRenderer->SetStencilBuffer(1);
					gpRenderer->SetStencilTestOp(7);
					gpRenderer->SetStencilWriteOp(2, 1, 0);
					firstObject->Render();
					FUN_inline_FlushCache(1);
					gpRenderer->SetStencilBuffer(0);
					gpRenderer->SetZBuffer(1);
					drawn++;
				}

				if (cApplication::GetApp()->DrawOverdrawMap()) {
					gpRenderer->SetStencilBuffer(1);
					gpRenderer->SetStencilTestOp(7);
					gpRenderer->SetStencilWriteOp(2, 6, 0);
					gpRenderer->SetStencilWriteOp(1, 6, 0);
				}

				list = &MainpObjectList[drawn];
				end = &MainpObjectList[count];
				do {
					cObject* drawable = *list;
					if (!(((drawable->m_flags.FUN_inline_Bits() >> 1) & 8) | (drawable->m_flags.FUN_inline_Bits() & 8))) {
						drawable->Render();
					}

					list++;
				} while (list != end);

				FUN_inline_FlushCache(1);
				gpRenderer->SyncDraw();
				FUN_inline_FlushCache(2);
				gpRenderer->SyncDraw();
				FUN_inline_FlushCache(0);
			}
			else {
				if (cApplication::GetApp()->DrawOverdrawMap()) {
					gpRenderer->SetStencilBuffer(1);
					gpRenderer->SetStencilTestOp(7);
					gpRenderer->SetStencilWriteOp(2, 6, 0);
					gpRenderer->SetStencilWriteOp(1, 6, 0);
				}
			}

			gpRenderer->FilterScreen();
			if (camera->m_viewOverlaysType != -1) {
				g_overlayManager.RenderOverlay(0);
			}

			if (cApplication::GetApp()->DrawOverdrawMap()) {
				int i;
				int j;
				sOverlayProps quad;
				cTextureBlends state;

				state.FUN_inline_Reset(1);
				state.FUN_inline_AddLayer(0, -1, 0, 0);
				quad.m_texture = cTextureRect(-1, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
				quad.m_transparency = tNotTransparent;
				quad.m_color = 0xffffffff;

				gpRenderer->SetZBuffer(0);
				for (i = 0; i < 32; i++) {
					quad.m_rect[0] = sVec2(0.0f, (float) i * 0.03125f);
					quad.m_rect[1] = sVec2(0.02349624f, (float) (i + 1) * 0.03125f);
					FUN_inline_SetSamplers(2, i);
					gpRenderer->RenderOverlay(&quad, state);
				}

				FUN_inline_SetSamplers(0, i);

				quad.m_rect[0] = sVec2(0.0f, 0.0f);
				quad.m_rect[1] = sVec2(1.0f, 1.0f);
				gpRenderer->SetRenderPipeline(tContourRendering);
				for (j = 0; j < 32; j++) {
					quad.m_color = gpRenderer->ConvertHSVToBGR((j + 18) * 8 % 360, 0x3ff, 0x3ff);
					gpRenderer->RenderOverlay(&quad, state);
					gpRenderer->SetRenderPipeline(tNextContourRendering);
				}

				gpRenderer->SetRenderPipeline(tUndoContourRendering);
				gpRenderer->SetZBuffer(1);
			}
		}

		for (idx = first; idx < NumOfWorldObjects; idx++) {
			cObject* object = MainpObjectList[idx];
			if ((object->m_type.m_id & 0xffffff00) != 0x300) {
				break;
			}

			cCamera* camera = (cCamera*) object;
			if (camera->m_cameraIsActive != 0 && !camera->m_flags.NeedsIniting) {
				camera->Use();
				if (camera->m_viewOverlaysType != -1) {
					g_overlayManager.RenderOverlay(1);
				}
			}
		}
	}

	TimeBar_Stop(timer);
	finish = TimeBar_Start(String24("Finish Rendering"));
	if (canRender == 1) {
		gpRenderer->FinishRendering();
	}

	gpRenderer->DisplayBackSurface();
	if (!gpRenderer->SkyBoxClearsZBuffer()) {
		gpRenderer->EraseBackSurface(7);
	}

	TimeBar_Stop(finish);
	vizReset();
}

// FUNCTION: LEGORACERS2 0x4ab1c0
int cObjectList::GetNumWorldCameras()
{
	int n = 0;

	for (unsigned int i = 0; i < NumOfWorldObjects; i++) {
		if ((int) (MainpObjectList[i]->m_type.m_id & 0xffffff00) < 0x300) {
			continue;
		}

		cObject* object = MainpObjectList[i];
		if ((object->m_type.m_id & 0xffffff00) != 0x300) {
			break;
		}

		if (!(object->m_flags.FUN_inline_Bits() & 1) && ((sUnk0x1cc*) object)->m_unk0x1cc) {
			n++;
		}
	}

	return n;
}

// FUNCTION: LEGORACERS2 0x4ab220
cObject* cObjectList::GetWorldCamera(int p_index)
{
	int n = 0;

	for (unsigned int i = 0; i < NumOfWorldObjects; i++) {
		if ((int) (MainpObjectList[i]->m_type.m_id & 0xffffff00) < 0x300) {
			continue;
		}

		cObject* object = MainpObjectList[i];
		if ((object->m_type.m_id & 0xffffff00) != 0x300) {
			break;
		}

		if (!(object->m_flags.FUN_inline_Bits() & 1) && ((sUnk0x1cc*) object)->m_unk0x1cc) {
			if (n == p_index) {
				return object;
			}

			n++;
		}
	}

	return 0;
}
