#include "speedconv.h"
#include "maths.h"

#include "worldsnow.h"

#include "memmanager.h"
#include "model.h"
#include "profile.h"
#include "random.h"
#include "reverb.h"

#include <math.h>
#include "occlusion.h"
#include "camera.h"

// Compiler-generated: the maths.h 2 pi initialiser (0x46d7d0 / 0x46d7e0, DOUBLE_PI at 0x571b98).



// Vector sum with the first operand copied by value (the original copies it into a temporary first).
inline Vector FUN_inline_SnowAdd(Vector p_a, const Vector& p_b)
{
	p_a += p_b;
	return p_a;
}


// A flake colour: one intensity byte as alpha and grey (the original stores the alpha byte first, PS2 too).
inline cBGRA FUN_inline_FlakeColour(unsigned char p_value)
{
	cBGRA colour;
	colour.m_alpha = p_value;
	colour.m_red = colour.m_green = colour.m_blue = p_value;
	return colour;
}

// cOverlay::SetAngle stores one 4-byte value (here a rotation in radians).
inline void FUN_inline_SetSpriteSpin(cOverlay* p_sprite, float p_spin)
{
	p_sprite->SetAngle(p_spin);
}

// The spin currently stored in a sprite.
inline float FUN_inline_GetSpriteSpin(cOverlay* p_sprite)
{
	return p_sprite->m_desc.m_angle;
}


// Slot 6 is 0x46d6f0 in the rain unit (the same code serves both classes).
// FUNCTION: LEGORACERS2 0x46d6f0 FOLDED
int cWorldSnowManager::UpdateObject(float p_time)
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_snow[i]->Update();
	}
	return 0;
}
// FUNCTION: LEGORACERS2 0x46d7f0
float sSnowSlot::FUN_0046d7f0()
{
	float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f;
	return (r - 0.1f) * 1.2f;
}

// FUNCTION: LEGORACERS2 0x46d830
cWorldSnow::cWorldSnow(sWorldSnowDesc* p_desc, cObject* p_owner) : m_flakes(0), m_numFlakes(0)
{
	m_numFlakes = p_desc->m_numFlakes & ~1;
	m_mode = p_desc->m_mode;
	m_owner = (cCamera*) p_owner;
}

// FUNCTION: LEGORACERS2 0x46d880
void sSnowSlot::FUN_0046d880(float p_aspect)
{
	float rnd = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next();
	float size = (rnd - 1.0f) * 0.03f + 0.05f;
	float y = FUN_0046d7f0();
	float x = FUN_0046d7f0();
	m_sprite->SetPosition(sVec2(x, y));
	m_sprite->SetSize(sVec2(size, size * p_aspect));

	FUN_inline_SetSpriteSpin(m_sprite, FUN_inline_NonCriticalScaled(g_pi + g_pi));

	m_life = FloatToInt(cRandom::GetRandomWrapper()->m_float1.FUN_inline_Range(150.0f, 250.0f));
	float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f;
	m_cur = 0;
	m_age = 0;
	m_target = 0;
	m_spin = (r + r) - 1.0f;
}

// FUNCTION: LEGORACERS2 0x46d9e0
float cWorldSnow::FUN_0046d9e0()
{
	float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f;
	return (r - 0.5f) * 50.0f;
}

// FUNCTION: LEGORACERS2 0x46da20
void cWorldSnow::Initialise()
{
	int i;
	sOverlayProps desc;

	m_pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_prevPos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_gustTimer = -300;
	m_mode = 0;
	m_outside = 1;
	m_intensity = 1.0f;
	m_vel = FUN_inline_Vec3(0.0f, -0.1f, 0.0f);
	m_aspect = (float) m_owner->m_windowCoords.m_width / (float) m_owner->m_windowCoords.m_height;

	m_tex1 = cRenderer::Instance()->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake1.tga", 0, -1, 1, 1);
	m_tex2 = cRenderer::Instance()->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_flakes = (cParticle**) mm->GetMemory(m_numFlakes * 4, "Snow particles");

	// Take the flakes from the pool; an odd number is trimmed so that both halves are equal.
	int got;
	for (got = 0; got < m_numFlakes; got++) {
		cParticle* node = gParticleManager.GetParticle();
		if (node == 0) {
			break;
		}
		m_flakes[got] = node;
	}
	if (got & 1) {
		got--;
		gParticleManager.FreeParticle(m_flakes[got]);
	}
	m_numFlakes = got;
	SetupParticles();

	// The lens sprites, hidden until a flake lands.
	desc.m_color = 0xffffffff;
	desc.m_mode = 0;
	desc.m_transparency = tAdditiveColour;
	desc.m_viewport = tOverlayCameraWorldView;
	desc.m_texture = cTextureRect(m_tex1, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
	for (i = 0; i < 15; i++) {
		desc.m_rect[0] = desc.m_rect[1] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] += sVec2(0.05f, 0.05f); // VC6 folds x (0 + 0.05) and keeps the y add
		desc.m_angle = 0.0f;
		m_slots[i].m_sprite = g_overlayManager.GetOverlay(desc);
		m_slots[i].m_sprite->SetVisibility(0);
		m_slots[i].m_active = 0;
	}
}


// FUNCTION: LEGORACERS2 0x46dcd0
int cWorldSnow::Update()
{
	int i;
	int spawn = 0;
	Vector hi = m_pos;
	Vector lo = m_pos;
	Vector oldVel = m_vel;

	if (cOcclusionDeterminer::pOcclusionDeter != 0) {
		m_outside = ((int*) cOcclusionDeterminer::pOcclusionDeter)[3] != 1;
	}

	int fade = 0;
	if (m_outside != 1) {
		fade = 1;
	}
	else {
		m_outside = gTheGameManager.m_pReverbAreaManager->IsOutsideAllAreas(m_owner);
		if (m_outside != 1) {
			fade = 1;
		}
		else {
			m_intensity = cAtomPhysics::Physics30FPSRatio * 0.008333334f + m_intensity;
			if (m_intensity > 1.0f) {
				m_intensity = 1.0f;
			}
		}
	}

	if (fade) {
		m_intensity = m_intensity - cAtomPhysics::Physics30FPSRatio * 0.06666667f;
		if (m_intensity < 0.0f) {
			m_intensity = 0.0f;
		}
	}

	cBGRA color = FUN_inline_FlakeColour((unsigned char) FloatToInt(m_intensity * 255.0f));

	hi.m_x += 25.0f;
	hi.m_y += 25.0f;
	hi.m_z += 25.0f;
	lo.m_x -= 25.0f;
	lo.m_y -= 25.0f;
	lo.m_z -= 25.0f;

	if (m_gustTimer == -300) {
		if (cRandom::GetRandomWrapper()->FUN_inline_Rand() > 0.995f) {
			if (m_mode == 1) {
				m_gust = Vector(((cRandom::GetRandomWrapper()->FUN_inline_Rand()) - 0.5f) * 0.2f, -0.15f, ((cRandom::GetRandomWrapper()->FUN_inline_Rand()) - 0.5f) * 0.2f);
			}
			else {
				m_gust = Vector(((cRandom::GetRandomWrapper()->FUN_inline_Rand()) - 0.5f) * 0.2f, -0.1f, ((cRandom::GetRandomWrapper()->FUN_inline_Rand()) - 0.5f) * 0.2f);
			}
			m_gust -= m_vel;
			m_gustTimer = 200;
			m_gust *= 0.005f;
		}
	}
	else {
		m_gustTimer--;
		if (0 < m_gustTimer) {
			m_vel += m_gust;
		}
	}

	// Keep the flakes in the box around the camera and move them.
	if (m_intensity > 0.0f) {
		cParticle** flake = m_flakes;
		for (i = 0; i < m_numFlakes; i++, flake++) {
			// (*flake)-> at every use (the original reloads the pointer after each store); the velocity
			// update goes through a local because the original does not reload between -= and +=.
			if ((*flake)->GetPosition().m_x > hi.m_x) {
				(*flake)->GetPosition().m_x = (*flake)->GetPosition().m_x - 50.0f;
			}
			else if ((*flake)->GetPosition().m_x < lo.m_x) {
				(*flake)->GetPosition().m_x = (*flake)->GetPosition().m_x + 50.0f;
			}
			if ((*flake)->GetPosition().m_y > hi.m_y) {
				(*flake)->GetPosition().m_y = (*flake)->GetPosition().m_y - 50.0f;
			}
			else if ((*flake)->GetPosition().m_y < lo.m_y) {
				(*flake)->GetPosition().m_y = (*flake)->GetPosition().m_y + 50.0f;
			}
			if ((*flake)->GetPosition().m_z > hi.m_z) {
				(*flake)->GetPosition().m_z = (*flake)->GetPosition().m_z - 50.0f;
			}
			else if ((*flake)->GetPosition().m_z < lo.m_z) {
				(*flake)->GetPosition().m_z = (*flake)->GetPosition().m_z + 50.0f;
			}

			// Replace the old wind in the flake's velocity with the new one, then move it.
			cParticle* node = *flake;
			node->GetVelocity() -= oldVel;
			node->GetVelocity() += m_vel;
			Vector& vel = (*flake)->GetVelocity(); // UNSURE-REF: reference local reproduces original order; author intent unverified
			(*flake)->GetPosition() += vel;
			(*flake)->m_colour = color;
		}
	}

	if (m_owner != 0) {
		Vector delta = *m_owner->GetPos();
		delta -= m_prevPos;
		m_prevPos = *m_owner->GetPos();
		float dx = delta.m_x;
		float dy = delta.m_y;
		float dz = delta.m_z;
		// match-only DOUBLE-PAREN: likely a length macro. op59: PS2 has the same statement (delta in registers,
		// x*x + y*y + z*z, sqrt); the +1 record's real source is not identified. Each layer is one expression record; with the
		// (*flake)-> spellings above they put the function at the original's temp-pool count, which is what
		// orders the length's square terms (x from memory first: SUM-POOL-WRAP, op55).
		float speed = ((delta.GetLength()));
		Matrix m = *m_owner->GetMatrix();
		Vector fwd = m.FUN_inline_GetColumn(2);

		if (speed > 0.005f) {
			if ((dy * fwd.m_y + dz * fwd.m_z) + dx * fwd.m_x > 0.0f) {
				float r = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f;
				if (r > 1.0f - (speed < 1.0f ? speed : 1.0f) * 0.5f) {
					spawn = 1;
				}
			}
		}
		else if ((fwd.m_z * m_vel.m_z + fwd.m_y * m_vel.m_y) + fwd.m_x * m_vel.m_x < 0.0f) {
			if (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f > 0.95f) {
				spawn = 1;
			}
		}
	}

slots:
	for (i = 0; i < 15; i++) {
		sSnowSlot* s = &m_slots[i];
		if (s->m_active == 1) {
			int age = s->m_age;
			s->m_age = age + 1;
			if (age >= 0x1e) {
				float v = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f) * 0.8f;
				s->m_target = FloatToInt(v) + 2;
				m_slots[i].m_age = 0;
			}
			if (s->m_cur < s->m_target) {
				s->m_cur++;
			}
			else if (s->m_cur > s->m_target) {
				s->m_cur--;
			}

			sVec2 move(0.0f, (float) s->m_cur * 0.000125f);
			s->m_sprite->MovePosition(move);
			FUN_inline_SetSpriteSpin(s->m_sprite,
									 (0.00390625f * (float) s->m_cur) * s->m_spin + FUN_inline_GetSpriteSpin(s->m_sprite));

			s->m_life--;
			if (s->m_life <= 0) {
				s->m_active = 0;
			}
		}
		else if (spawn == 1) {
			spawn = 0;
			if (m_outside == 1) {
				s->FUN_0046d880(m_aspect);
				s->m_active = 1;
			}
		}

		int life = s->m_life; // the grey of the fade (the original loads the int once)
		s->m_sprite->SetColour(cBGRA(life, life, life, life));
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x46e340
void cWorldSnow::Render()
{
	int i;
	if (m_owner != gpCurrentCamera) {
		for (i = 0; i < 15; i++) {
			m_slots[i].m_sprite->SetVisibility(0);
		}
	}
	else {
		for (i = 0; i < 15; i++) {
			m_slots[i].m_sprite->SetVisibility(m_slots[i].m_active);
		}
		cRenderer* view2 = cRenderer::Instance();
		view2->m_caches[0]->Add(tEffectRenderer, 0, this, 1);
	}
}

// FUNCTION: LEGORACERS2 0x46e3a0
void cWorldSnow::RenderDirectly(void* p_a)
{
	if (0 < m_numFlakes) {
		int i;
		Matrix* matrix = m_owner->GetMatrix();
		Vector ahead(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
		ahead *= 25.0f;
		Vector center = FUN_inline_SnowAdd(*m_owner->GetPos(), ahead);
		Vector moved = m_pos;
		m_pos = center;
		moved -= center;
		if (moved.GetLength() > 12.5f) {
			SetupParticles();
		}

		if (m_intensity > 0.0f) {
			Quaternion identity;
			(Vector&) identity = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			identity.m_w = 1.0f;
			gpRenderer->SetWorldMatrix(&identity, &Vector(0.0f, 0.0f, 0.0f));

			cParticle** flake = m_flakes;
			cRenderer::Instance()->SetRenderPipeline(tParticleRendering);
			for (i = 0; i < 2; i++) {
				int tex;
				if (i == 0) {
					tex = m_tex1;
				}
				else {
					tex = m_tex2;
				}
				cParticle** end = flake + (m_numFlakes >> 1);
				cParticle* first = *m_flakes;
				cRenderer::Instance()->SetupParticleRendering(tex, first->m_transparency, first->FUN_inline_GetXSize(), first->FUN_inline_GetMaxSize());
				for (; flake < end; flake++) {
					cRenderer::Instance()->RenderParticle(**flake);
				}
			}
			cRenderer::Instance()->SetRenderPipeline(tUndoParticleRendering);
		}
	}
}

// FUNCTION: LEGORACERS2 0x46e5c0
void cWorldSnow::Shutdown()
{
	int i;
	for (i = 0; i < 15; i++) {
		m_slots[i].m_sprite->Free();
	}

	cParticle** flake = m_flakes;
	for (i = 0; i < m_numFlakes; i++, flake++) {
		gParticleManager.FreeParticle(*flake);
	}
	m_numFlakes = 0;

	if (m_flakes != 0) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_flakes);
	}
	m_flakes = 0;

	cRenderer::Instance()->UnloadTexture(m_tex2, 1);
	cRenderer::Instance()->UnloadTexture(m_tex1, 1);
}

// FUNCTION: LEGORACERS2 0x46e650
void cWorldSnow::FUN_0046e650(Vector* p_out)
{
	if (m_mode == 1) {
		*p_out = Vector(0.0f, -0.1f, 0.0f);
		return;
	}
	float z = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f - 0.5f) * 0.1f;
	float y = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f - 0.5f) * 0.05f - 0.1f;
	float x = (cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next() - 1.0f - 0.5f) * 0.1f;
	*p_out = Vector(x, y, z);
}

// FUNCTION: LEGORACERS2 0x46e770
void cWorldSnow::SetupParticles()
{
	int pass;
	cBGRA color = FUN_inline_FlakeColour((unsigned char) FloatToInt(m_intensity * 255.0f));

	if (cOcclusionDeterminer::pOcclusionDeter != 0) {
		m_outside = ((int*) cOcclusionDeterminer::pOcclusionDeter)[3] != 1;
	}
	if (m_outside == 1) {
		m_outside = gTheGameManager.m_pReverbAreaManager->IsOutsideAllAreas(m_owner);
	}
	m_intensity = m_outside == 0 ? 0.0f : 1.0f;

	cParticle** flake = m_flakes;
	for (pass = 0; pass < 2; pass++) {
		int tex;
		if (pass == 0) {
			tex = m_tex1;
		}
		else {
			tex = m_tex2;
		}
		int i = 0;
		if ((m_numFlakes & ~1) > 0) {
			do {
				cParticle* node = *flake;
				FUN_0046e650(&node->GetVelocity());
				(*flake)->m_colour = color;
				(*flake)->m_transparency = tAdditiveColour;
				float z = FUN_0046d9e0();
				float y = FUN_0046d9e0();
				float x = FUN_0046d9e0();
				node = *flake;
				node->GetPosition() = m_pos;
				flake++;
				node = flake[-1];
				node->m_xSize = 0.5f;
				node->m_ySize = 0.5f;
				flake[-1]->m_maxSize = 0.04f;
				flake[-1]->GetPosition() += Vector(x, y, z);
				flake[-1]->m_texture = cTextureRect(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
				i++;
			} while (i < (m_numFlakes >> 1));
		}
	}
}

// FUNCTION: LEGORACERS2 0x46e920
cWorldSnowManager::cWorldSnowManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_count(0)
{
	m_desc = *(sWorldSnowDesc*) p_desc;
}

// FUNCTION: LEGORACERS2 0x46e9b0
void cWorldSnowManager::InitialiseObject()
{
	int i;
	int detail = cRenderer::Instance()->m_detailLevel;
	float scale = 1.0f;
	cObjectList* list = cObjectList::GetpObjList();
	cObject::InitialiseObject();

	m_count = list->GetNumWorldCameras();
	if (m_count > 4) {
		m_count = 4;
	}

	if (m_count != 0) {
		int perCamera = m_desc.m_numFlakes / m_count;
		m_desc.m_numFlakes = perCamera;
		if (detail <= 6) {
			scale = 1.0f - (float) (6 - detail) * 0.15f;
		}
		else if (detail >= 8) {
			scale = (float) (detail - 8) * 0.2f + 1.0f;
		}
		m_desc.m_numFlakes = FloatToInt((float) perCamera * scale);

		for (i = 0; i < m_count; i++) {
			cWorldSnow* snow = new cWorldSnow(&m_desc, list->GetWorldCamera(i));
			m_snow[i] = snow;
			snow->Initialise();
		}
	}
}

// FUNCTION: LEGORACERS2 0x46ead0 FOLDED
void cWorldSnowManager::Render()
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_snow[i]->Render();
	}
}

// FUNCTION: LEGORACERS2 0x46eb00
void cWorldSnowManager::ShutDownObject()
{
	int i;
	for (i = m_count - 1; i >= 0; i--) {
		m_snow[i]->Shutdown();
		if (m_snow[i] != 0) {
			delete m_snow[i];
		}
	}
	cObject::ShutDownObject();
}

// 0x46eb40 / 0x46eb50: compiler-generated static initialiser of the factory below.
// GLOBAL: LEGORACERS2 0x571ba0
cRegisterWorldSnow g_worldSnowFactory = cRegisterWorldSnow("cWorldSnow");

// GLOBAL: LEGORACERS2 0x54714c
cObjectFactory* g_unk0x54714c = &g_worldSnowFactory;

