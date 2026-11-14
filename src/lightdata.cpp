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

// The device inside the display instance at 0x58b140.
extern IDirect3DDevice8* g_unk0x58b8f0;

inline cDisplay* GetDisplay()
{
	return (cDisplay*) &g_unk0x58b140;
}

inline void sLightSlot::FUN_inline_SwitchOn()
{
	IDirect3DDevice8* device = g_unk0x58b8f0;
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
	if (m_unk0x38 != -1 && g_unk0x58b8f0) {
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
			g_unk0x58b8f0->LightEnable(slot->m_id, 1);
			slot->m_flags |= 8;
		}
		slot->m_flags |= 2;
	}
	else {
		sLightSlot* slot = GetDisplay()->FUN_004bf840(m_unk0x38);
		if (slot->m_flags & 8) {
			g_unk0x58b8f0->LightEnable(slot->m_id, 0);
			slot->m_flags &= 0xfff7;
		}
		slot->m_flags &= 0xfffd;
	}
	m_unk0x30 = p_enable;
}

// GLOBAL: LEGORACERS2 0x53590c
const float g_unk0x53590c = 1.0f / 255.0f;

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
	sVec3 zero;

	GetDisplay()->FUN_004bf7a0(m_unk0x38, &light);
	FUN_004beef0(light, this);
	zero.m_x = zero.m_y = 0.0f;
	light->Type = D3DLIGHT_POINT;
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
	p_light->Ambient.r = p_data->m_diffuse.m_x;
	p_light->Ambient.g = p_data->m_diffuse.m_y;
	p_light->Ambient.b = p_data->m_diffuse.m_z;
	p_light->Diffuse.r = p_data->m_specular.m_x;
	p_light->Diffuse.g = p_data->m_specular.m_y;
	p_light->Diffuse.b = p_data->m_specular.m_z;
	p_light->Specular.r = p_data->m_ambient.m_x;
	p_light->Specular.g = p_data->m_ambient.m_y;
	p_light->Specular.b = p_data->m_ambient.m_z;
}

// FUNCTION: LEGORACERS2 0x4bef60
void cDirectionalLight::FUN_004bef60()
{
	D3DLIGHT8* light;
	sVec3 zero;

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

// FUNCTION: LEGORACERS2 0x4bf0a0
int cDisplay::FUN_004bf0a0()
{
	int i = 0;
	sLightSlot* slot = m_lights;
	for (; i < 32; i++, slot++) {
		if (!(slot->m_flags & 1)) {
			m_numLights = i + 1;
			slot->m_flags = 1;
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
		g_unk0x58b8f0->LightEnable(slot->m_id, 0);
		slot->m_flags &= 0xfff7;
	}
	slot->m_flags = 0;
	if (p_id == m_numLights - 1) {
		--m_numLights;
	}
}

// FUNCTION: LEGORACERS2 0x4bf680
void sLightSlot::FUN_004bf680(int p_enable)
{
	if (p_enable == 0) {
		if (m_flags & 8) {
			g_unk0x58b8f0->LightEnable(m_id, 0);
			m_flags &= 0xfff7;
		}
	}
	else if (!(m_flags & 8)) {
		g_unk0x58b8f0->LightEnable(m_id, 1);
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
					g_unk0x58b8f0->LightEnable(slot->m_id, 1);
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
void cDisplay::FUN_004bf7c0(int p_id, const sVec3* p_position, const sVec3* p_direction, float p_range)
{
	// Addressed from the display base plus the slot offset: the original keeps 0xc6290 as a displacement.
	char* base = (char*) this + p_id * 0x70;
	*(float*) (base + 0xc6294) = p_range;
	*(sVec3*) (base + 0xc62cc) = *p_position;
	*(sVec3*) (base + 0xc62d8) = *p_direction;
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
	float b = 0.0f;
	float g = 0.0f;
	float local_c = 0.0f;
	float r = 0.0f;
	float local_10 = 0.0f;
	sLightSlot* slot = m_lights;
	int n = m_numLights;
	if (n > 0) {
		do {
			if ((slot->m_flags & 4) == 4 && slot->m_light.Type == D3DLIGHT_DIRECTIONAL) {
				r += slot->m_light.Diffuse.r;
				g += slot->m_light.Diffuse.g;
				b += slot->m_light.Diffuse.b;
			}
			slot++;
			n--;
		} while (n != 0);
		local_c = g;
		local_10 = r;
		if (r > g) {
			g = local_10;
		}
	}
	if (g > b) {
		if (local_10 > local_c) {
			return local_10;
		}
		b = local_c;
	}
	return b;
}
