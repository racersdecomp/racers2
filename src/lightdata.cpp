#include "display.h"
#include "light.h"
#include "maths.h"
#include "renderstate.h"

// The light handle code of the display / light objects (0x4becc0 - 0x4bf900): the second base
// class cLightData of the light objects (s5 branch, light.h), the 32-slot Direct3D light table of
// cDisplay (0xc6290) and the helpers that fill a D3DLIGHT8 from a light object.

// Hand-written fill (see display.cpp): size immediate, destination in a spilled local.
#define ZERO_MEMORY(p_dst, p_size, p_label)                                                       \
	{                                                                                              \
		void* zeroDst = (p_dst);                                                                   \
		__asm mov edx, p_size __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, zeroDst          \
		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes:        \
		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep stosb                \
		__asm p_label##_done:                                                                      \
	}


inline cDisplay* GetDisplay()
{
	return &g_display;
}

inline void sLightSlot::FUN_inline_SwitchOn()
{
	IDirect3DDevice8* device = g_display.m_device;
	device->LightEnable(m_id, 1);
	m_flags |= 8;
}

// FUNCTION: LEGORACERS2 0x4bece0
void cLightData::FUN_004bece0()
{
	m_unk0x38 = GetDisplay()->FUN_004bf0a0();
}

// FUNCTION: LEGORACERS2 0x4bed00
cLightData::~cLightData()
{
	if (m_unk0x38 != -1 && g_display.m_device) {
		GetDisplay()->FUN_004bf0f0(m_unk0x38);
		m_unk0x38 = -1;
	}
}

// FUNCTION: LEGORACERS2 0x4bed30
void cLightData::FUN_004bed30(int p_enable)
{
	if (p_enable == 1) {
		sLightSlot* slot = GetDisplay()->FUN_004bf840(m_unk0x38);
		if (!(slot->m_flags & 8)) {
			g_display.m_device->LightEnable(slot->m_id, 1);
			slot->m_flags |= 8;
		}
		slot->m_flags |= 2;
	}
	else {
		sLightSlot* slot = GetDisplay()->FUN_004bf840(m_unk0x38);
		if (slot->m_flags & 8) {
			g_display.m_device->LightEnable(slot->m_id, 0);
			slot->m_flags &= 0xfff7;
		}
		slot->m_flags &= 0xfffd;
	}
	m_unk0x30 = p_enable;
}

// GLOBAL: LEGORACERS2 0x53590c
extern const float g_unk0x53590c = 1.0f / 255.0f;

// FUNCTION: LEGORACERS2 0x4bedb0
void cSceneAmbient::FUN_004bedb0()
{
	float colour[4];
	colour[0] = m_ambient[0] * g_unk0x53590c;
	colour[1] = m_ambient[1] * g_unk0x53590c;
	colour[2] = m_ambient[2] * g_unk0x53590c;
	colour[3] = m_ambient[3] * g_unk0x53590c;
	GetDisplay()->FUN_004dfec0(colour);
}

// Light colours of a light object (its cLightData at 0x58) into a D3DLIGHT8.
// FUNCTION: LEGORACERS2 0x4bee30
void cPointLight::FUN_004bee30()
{
	D3DLIGHT8* light;
	Vector zero;

	GetDisplay()->FUN_004bf7a0(m_unk0x38, &light);
	FUN_004beef0(light, this);
	light->Type = D3DLIGHT_POINT;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	light->Range = m_unk0xa0.m_x;
	light->Attenuation0 = 0.0f;
	light->Attenuation1 = m_unk0xa0.m_z;
	light->Attenuation2 = 0.0f;
	light->Falloff = 1.0f;
	GetDisplay()->FUN_004bf7c0(m_unk0x38, &m_position, &zero, m_unk0xa0.m_x);
}

// FUNCTION: LEGORACERS2 0x4beef0
void FUN_004beef0(_D3DLIGHT8* p_light, cLightData* p_data)
{
	__asm mov edx, 0x68 __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, p_light
	__asm shr ecx, 2 __asm jecxz fill_bytes __asm rep stosd __asm fill_bytes:
	__asm mov ecx, edx __asm and ecx, 3 __asm je fill_done __asm rep stosb
	__asm fill_done:
	p_light->Ambient.r = p_data->m_ambient.m_x;
	p_light->Ambient.g = p_data->m_ambient.m_y;
	p_light->Ambient.b = p_data->m_ambient.m_z;
	p_light->Diffuse.r = p_data->m_diffuse.m_x;
	p_light->Diffuse.g = p_data->m_diffuse.m_y;
	p_light->Diffuse.b = p_data->m_diffuse.m_z;
	p_light->Specular.r = p_data->m_specular.m_x;
	p_light->Specular.g = p_data->m_specular.m_y;
	p_light->Specular.b = p_data->m_specular.m_z;
}

// FUNCTION: LEGORACERS2 0x4bef60
void cDirectionalLight::FUN_004bef60()
{
	D3DLIGHT8* light;
	Vector zero;

	GetDisplay()->FUN_004bf7a0(m_unk0x38, &light);
	FUN_004beef0(light, this);
	light->Type = D3DLIGHT_DIRECTIONAL;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	GetDisplay()->FUN_004bf7c0(m_unk0x38, &zero, &m_direction, 2147483648.0f);
}

// FUNCTION: LEGORACERS2 0x4befe0
void cSpotLight::FUN_004befe0()
{
	D3DLIGHT8* light;

	GetDisplay()->FUN_004bf7a0(m_unk0x38, &light);
	FUN_004beef0(light, this);
	light->Type = D3DLIGHT_SPOT;
	light->Range = m_unk0xac.m_x;
	light->Attenuation0 = 0.0f;
	light->Attenuation1 = m_unk0xac.m_z;
	light->Attenuation2 = 0.0f;
	light->Theta = m_unk0xbc.m_x;
	light->Phi = m_unk0xbc.m_y;
	light->Falloff = m_unk0xbc.m_z;
	GetDisplay()->FUN_004bf7c0(m_unk0x38, &m_position, &m_direction, m_unk0xac.m_x);
}

// Stores a slot's flag word through its own pointer parameter: the original keeps the slot id load
// (in the inlined SwitchOn) after this store (b285, Q6).
static inline void FUN_inline_SetFlags(sLightSlot* p_slot, unsigned short p_flags)
{
	p_slot->m_flags = p_flags;
}

// FUNCTION: LEGORACERS2 0x4bf0a0
int cDisplay::FUN_004bf0a0()
{
	int i = 0;
	sLightSlot* slot = m_lights;
	for (; i < 32; i++, slot++) {
		if (!(slot->m_flags & 1)) {
			m_numLights = i + 1;
			FUN_inline_SetFlags(slot, 1);
			slot->FUN_inline_SwitchOn();
			slot->m_flags |= 2;
			return slot->m_id;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4bf0f0
void cDisplay::FUN_004bf0f0(int p_id)
{
	sLightSlot* slot = &m_lights[p_id];
	if (slot->m_flags & 8) {
		g_display.m_device->LightEnable(slot->m_id, 0);
		slot->m_flags &= 0xfff7;
	}
	slot->m_flags = 0;
	// The original compares unsigned (the id or the count is probably unsigned in its source).
	if ((unsigned int) p_id == (unsigned int) m_numLights - 1) {
		--m_numLights;
	}
}

// A light range of 2^31 means "always on" (compared from memory: a named const, not a literal; the orig
// address 0x53545c is the pooled 2^31 literal that model.cpp uses too, so it is not annotated here).
static const float c_lightRangeAlways = 2147483648.0f;

// Absolute value by clearing the sign bit (same inline as cineslot.cpp).
inline float FUN_inline_LightAbs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// Chooses which lights are on for an object at p_pos with a radius p_range, and the direction the
// lighting comes from. p_state is a cached result {mask of lights on, direction x, y, z}: when its
// mask is not -1 it is simply applied again; otherwise the mask is rebuilt from the lights that
// are requested (flag 2) and reach the object (a range of 2^31 means "always"), keeping at most 5
// and dropping the farthest ones. With p_computeDir == 1 the direction is the normalised sum of
// the lights' directions, weighted by their falloff, and is stored in p_state and m_lightDir.
// FUNCTION: LEGORACERS2 0x4bf150
void cDisplay::VTable0x03c(const Vector* p_pos, float p_range, int p_computeDir, unsigned int* p_state)
{
	int i;
	sLightSlot* slot;

	if (p_state[0] != 0xffffffff) {
		slot = m_lights;
		for (i = 0; i < m_numLights; i++, slot++) {
			if ((p_state[0] >> i) & 1) {
				slot->m_flags |= 4;
				slot->FUN_004bf680(1);
			}
			else {
				slot->m_flags &= 0xfffb;
				slot->FUN_004bf680(0);
			}
		}

		m_lightDir = *(Vector*) (p_state + 1);
		return;
	}

	Vector sum;
	Vector d;
	Vector dir;
	Vector fallback;
	int selected[32];
	int count;
	int numOn;
	float distSq;

	sum.m_x = 0.0f;
	sum.m_y = 0.0f;
	sum.m_z = 0.0f;
	p_state[0] = 0;
	count = 0;
	numOn = 0;
	slot = m_lights;
	for (i = 0; i < m_numLights; i++, slot++) {
		if ((slot->m_flags & 2) == 2) {
			if (m_lights[i].m_range == c_lightRangeAlways) {
				if (p_computeDir == 1) {
					sum.m_x += m_lights[i].m_light.Direction.x;
					sum.m_z += m_lights[i].m_light.Direction.z; // z before y: ilsolve E5 move, 92.35 -> 93.96 (sm1)
					sum.m_y += m_lights[i].m_light.Direction.y;
				}

				p_state[0] |= 1 << i;
				slot->m_flags |= 4;
				slot->FUN_004bf680(1);
				numOn++;
			}
			else {
				d = *p_pos;
				d.m_x = d.m_x - m_lights[i].m_light.Position.x;
				d.m_y = d.m_y - m_lights[i].m_light.Position.y;
				d.m_z = d.m_z - m_lights[i].m_light.Position.z;
				distSq = d.FUN_inline_LengthSqZyx();
				float range = m_lights[i].m_range;
				float reach = range + p_range;
				float reachSq = reach * reach;
				if (reachSq > distSq) {
					if (p_computeDir == 1 && d.FUN_inline_LengthSqZyx() > 0.001f) {
						float weight = 1.0f - distSq / reachSq;
						if (m_lights[i].m_light.Type == 2) {
							weight = weight * 0.25f;
						}

						dir = d;
						dir.FUN_004a4c80();
						dir.m_x = dir.m_x * weight;
						dir.m_y = dir.m_y * weight;
						dir.m_z = dir.m_z * weight;
						sum.m_x += dir.m_x;
						float sy = sum.m_y; // match-only: y and z load the sum first
						sum.m_y = sy + dir.m_y;
						float sz = sum.m_z;
						sum.m_z = sz + dir.m_z;
					}

					if (count < 0x20) {
						selected[count++] = i;
						p_state[0] |= 1 << i;
						slot->m_flags |= 4;
						slot->FUN_004bf680(1);
						numOn++;
					}
					else {
						slot->m_flags &= 0xfffb;
						slot->FUN_004bf680(0);
					}
				}
				else {
					slot->m_flags &= 0xfffb;
					slot->FUN_004bf680(0);
				}
			}
		}
	}

	if (p_computeDir == 1) {
		if (FUN_inline_LightAbs(-sum.m_x) <= 0.0001f && FUN_inline_LightAbs(-sum.m_y) <= 0.0001f
			&& FUN_inline_LightAbs(-sum.m_z) <= 0.0001f) {
			fallback.m_x = 0.35f;
			fallback.m_y = -1.0f;
			fallback.m_z = 0.35f;
			sum = fallback;
		}

		sum.FUN_004a4c80();
		Vector* state = (Vector*) (p_state + 1);
		*state = sum;
		m_lightDir = sum;
	}

	while (numOn > 4) {
		int farthest = -1;
		float best = 0.0f;
		for (int k = 0; k < count; k++) {
			d = *p_pos;
			d -= *(Vector*) &m_lights[selected[k]].m_light.Position;
			if ((distSq = d.FUN_inline_LengthSqZyx()) > best) {
				best = distSq;
				farthest = k;
			}
		}

		if (farthest == -1) {
			return;
		}

		int light = selected[farthest];
		p_state[0] &= ~(1 << light);
		slot = &m_lights[light];
		slot->m_flags &= 0xfffb;
		if (slot->m_flags & 8) {
			g_display.m_device->LightEnable(slot->m_id, 0);
			slot->m_flags &= 0xfff7;
		}

		count--;
		numOn--;
		for (int j = farthest; j < count; j++) {
			selected[j] = selected[j + 1];
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bf680
void sLightSlot::FUN_004bf680(int p_enable)
{
	if (p_enable == 0) {
		if (m_flags & 8) {
			g_display.m_device->LightEnable(m_id, 0);
			m_flags &= 0xfff7;
		}
	}
	else if (!(m_flags & 8)) {
		g_display.m_device->LightEnable(m_id, 1);
		m_flags |= 8;
	}
}

// FUNCTION: LEGORACERS2 0x4bf6e0
void cDisplay::FUN_004bf6e0()
{
	m_device->LightEnable(0x1f, 1);
	m_device->LightEnable(0x1f, 0);
	sLightSlot* slot = m_lights;
	for (int i = 0; i < m_numLights; i++, slot++) {
		if ((slot->m_flags & 1) == 1) {
			m_device->SetLight(slot->m_id, &slot->m_light);
			if (slot->m_flags & 2) {
				slot->m_flags |= 4;
				if (!(slot->m_flags & 8)) {
					g_display.m_device->LightEnable(slot->m_id, 1);
					slot->m_flags |= 8;
				}
			}
			m_device->LightEnable(slot->m_id, (slot->m_flags >> 1) & 1);
		}
		else {
			m_device->LightEnable(slot->m_id, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bf7a0
void cDisplay::FUN_004bf7a0(int p_id, D3DLIGHT8** p_out)
{
	*p_out = &m_lights[p_id].m_light;
}

// FUNCTION: LEGORACERS2 0x4bf7c0
void cDisplay::FUN_004bf7c0(int p_id, const Vector* p_position, const Vector* p_direction, float p_range)
{
	// Addressed from the display base plus the slot offset: the original keeps 0xc6290 as a displacement.
	char* base = (char*) this + p_id * 0x70;
	*(float*) (base + 0xc6294) = p_range;
	*(Vector*) (base + 0xc62cc) = *p_position;
	*(Vector*) (base + 0xc62d8) = *p_direction;
	m_device->SetLight(p_id, (D3DLIGHT8*) (base + 0xc6298));
}

// FUNCTION: LEGORACERS2 0x4bf840
sLightSlot* cDisplay::FUN_004bf840(int p_id)
{
	return &m_lights[p_id];
}

// FUNCTION: LEGORACERS2 0x4bf860
float cDisplay::FUN_004bf860()
{
	D3DCOLORVALUE c;
	c.b = 0.0f;
	c.g = 0.0f;
	c.r = 0.0f;
	sLightSlot* slot = m_lights;
	int n = m_numLights;
	if (n > 0) {
		do {
			if ((slot->m_flags & 4) == 4 && slot->m_light.Type == D3DLIGHT_DIRECTIONAL) {
				c.r += slot->m_light.Diffuse.r;
				c.g += slot->m_light.Diffuse.g;
				c.b += slot->m_light.Diffuse.b;
			}
			slot++;
			n--;
		} while (n != 0);
	}
	return ((c.r > c.g) ? c.r : c.g) > c.b ? ((c.r > c.g) ? c.r : c.g) : c.b;
}
