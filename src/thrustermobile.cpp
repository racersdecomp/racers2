#include "speedconv.h"
#include "thrustermobile.h"

#include "maths.h"
#include "flarelist.h"
#include "gmglobals.h"
#include "model.h"
#include "waterfall.h"
#include <string.h>

// Unit 0x451cb0 - 0x452360. The 2 pi initialiser is 0x451cb0/0x451cc0 and the factory's is
// 0x452320/0x452330. 0x452350 is the compiler's this-adjusting thunk for the destructor in the
// cMobilePhysics vtable.

// FUNCTION: LEGORACERS2 0x451cd0
cThrusterMobile::cThrusterMobile(sThrusterMobileDesc* p_desc)
	: cGeneralMobile(9, p_desc), m_unk0x180(0), m_unk0x18c(p_desc->m_unk0xf0), m_unk0x190(p_desc->m_unk0xf4),
	  m_unk0x194(p_desc->m_unk0xf8), m_unk0x198(p_desc->m_unk0xfc)
{
}

// SYNTHETIC: LEGORACERS2 0x451d40
// cThrusterMobile::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x451d60
cThrusterMobile::~cThrusterMobile()
{
}

// Creates the two thruster steam points (first time only), puts the object into the "always
// update" state, and on the first call adds the thruster flares at THRUSTERPOS01/02 and the
// engine flare at FLAREPOS01 (positions come from the model's meshes of those names).
struct sThrVec3 : public Vector {
	sThrVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};
struct sThrQuat : public Quaternion {
	sThrQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x451d80
void cThrusterMobile::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		sSteamPointDesc desc;
		*(unsigned int*) desc.m_color = m_unk0x190;
		desc.m_unk0x68 = 1.0f;
		desc.m_unk0x58 = -0.45f;
		desc.m_unk0x54 = 0.5f;
		desc.m_unk0x6c = 0.15f;
		desc.m_unk0x64 = 0.25f;
		desc.m_unk0x60 = 0.5f;
		desc.m_unk0x5c = 0.75f;
		desc.m_unk0x74 = 1.0f;
		desc.m_unk0x70 = 0.5f;
		desc.m_rot = sThrQuat(sThrVec3(0.0f, 0.0f, 0.0f), 1.0f);
		m_unk0x184 = new cSteamPoint((sObjectDesc*) &desc);
		m_unk0x184->InitialiseObject();
		m_unk0x188 = new cSteamPoint((sObjectDesc*) &desc);
		m_unk0x188->InitialiseObject();
	}

	cGeneralMobile::InitialiseObject();
	m_flags = (m_flags & 0xffe03fff) | 0x2000;
	if (m_unk0x180 == 0) {
		m_unk0x180 = 1;
		sFlareDesc flare;
		unsigned char* thruster = (unsigned char*) &m_unk0x18c;
		flare.m_color.m_value = 0xffffffff;
		flare.m_texture = 0;
		flare.m_attach = this;
		flare.m_color.m_bytes.m_r = thruster[0];
		flare.m_color.m_bytes.m_g = thruster[1];
		flare.m_color.m_bytes.m_b = thruster[2];
		flare.m_color.m_bytes.m_a = thruster[3];
		flare.m_size = 1.25f;
		Vector pos;
		GetEffectPosition(&pos, "THRUSTERPOS01");
		flare.m_pos = pos;
		g_unk0x55449c->m_unk0x84->StartFlare(&flare);
		((cSteamPoint*) m_unk0x184)->AttachToObject((cUnk0x54*) (cMobilePhysics*) this, &pos);
		GetEffectPosition(&pos, "THRUSTERPOS02");
		flare.m_pos = pos;
		g_unk0x55449c->m_unk0x84->StartFlare(&flare);
		((cSteamPoint*) m_unk0x188)->AttachToObject((cUnk0x54*) (cMobilePhysics*) this, &pos);
		if (GetEffectPosition(&pos, "FLAREPOS01")) {
			flare.m_pos = pos;
			unsigned char* engine = (unsigned char*) &m_unk0x194;
			flare.m_color.m_bytes.m_r = engine[0];
			flare.m_color.m_bytes.m_g = engine[1];
			flare.m_color.m_bytes.m_b = engine[2];
			flare.m_color.m_bytes.m_a = engine[3];
			flare.m_size = 6.0f;
			flare.m_texture = m_unk0x198;
			g_unk0x55449c->m_unk0x84->StartFlare(&flare);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4520d0
void cThrusterMobile::ShutDownObject()
{
	cGeneralMobile::ShutDownObject();
	m_unk0x188->ShutDownObject();
	delete m_unk0x188;
	m_unk0x184->ShutDownObject();
	delete m_unk0x184;
}

// Finds the mesh of the model whose material texture has the base name p_name and returns the
// average of its vertices in p_out (0 when there is no such mesh).
// FUNCTION: LEGORACERS2 0x452110
int cThrusterMobile::GetEffectPosition(Vector* p_out, const char* p_name)
{
	Vector zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	*p_out = zero;
	cModel* model = m_unk0x48->m_unk0x08;
	int count = model->m_groups->m_numMeshes;
	int i;
	int offset = 0;
	for (i = 0; i < count; i++, offset += 0x3c) {
		cRenderGroup* mesh = (cRenderGroup*) ((char*) model->m_groups->m_meshes + offset);
		sUnk0x08* layer = mesh->FUN_inline_FindLayer(0);
		int id;
		if (layer) {
			id = layer->m_unk0x04.m_unk0x00;
		} else {
			id = -1;
		}

		cTextureObject* texture = g_renderer->VTable0x114(id);
		sFileName file(texture->m_name);
		String24 base;
		file.GetSmallerName(&base);
		if (strcmp(p_name, base.m_name) == 0) {
			cVertexBufferView* verts = mesh->m_unk0x0c;
			int n = verts->VTable0x30();
			verts->VTable0x04(0, n, 0, 0);
			verts->VTable0x4c(0);
			int left = n;
			if (n > 0) {
				do {
					Vector* v = verts->VTable0x58();
					p_out->m_x = p_out->m_x + v->m_x;
					p_out->m_y = v->m_y + p_out->m_y;
					p_out->m_z = v->m_z + p_out->m_z;
					verts->VTable0x50();
					left--;
				} while (left != 0);
			}

			verts->VTable0x08(0);
			g_renderer->GetMaterial(mesh->m_unk0x04)->m_unk0x44 = 2.0f;
			float scale = 1.0f / (float) n;
			p_out->m_x = scale * p_out->m_x;
			p_out->m_y = scale * p_out->m_y;
			p_out->m_z = scale * p_out->m_z;
			return 1;
		}
	}

	return 0;
}

// VTABLE: LEGORACERS2 0x531e00
class cRegisterThrusterMobile : public cObjectFactory {
public:
	cRegisterThrusterMobile() : cObjectFactory("cThrusterMobile") {}
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// FUNCTION: LEGORACERS2 0x4522f0
cObject* cRegisterThrusterMobile::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cThrusterMobile((sThrusterMobileDesc*) p_desc);
}

// GLOBAL: LEGORACERS2 0x56f6e0
cRegisterThrusterMobile g_thrusterMobileFactory;

// GLOBAL: LEGORACERS2 0x543518
cObjectFactory* g_unk0x543518 = &g_thrusterMobileFactory;
