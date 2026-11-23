#include "skybox.h"

#include "modelinstance.h"

// Vector with a component constructor and a quaternion built from a vector part and w (the original
// builds the identity placement from zero-vector temporaries).
struct sSkyVec3 : public Vector {
	sSkyVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sSkyQuat : public Quaternion {
	sSkyQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x4e8ea0
cSkyBox::cSkyBox(sObjectDesc* p_desc) : cObject(2, p_desc, 0), m_unk0x58(-1)
{
	if (!((sObjectDesc*) &m_flags)->GetEditorSleepAll()) {
		g_renderer->VTable0xa4(1);
	}

	sSkyQuat rot(sSkyVec3(0, 0, 0), 1.0f);
	CreateRenderObject((char*) &p_desc->m_placement, (float*) &sSkyVec3(0, 0, 0), &rot.m_x, 1);
}

// SYNTHETIC: LEGORACERS2 0x4e8f60
// cSkyBox::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4e8f80
cSkyBox::~cSkyBox()
{
	if (!((sObjectDesc*) &m_flags)->GetEditorSleepAll()) {
		g_renderer->VTable0xa4(0);
	}

	DeleteRenderObject();
}

// The six sky box face names (the first six pointers sit just before the factory pointer 0x54aff4).
// GLOBAL: LEGORACERS2 0x54afdc
char* g_unk0x54afdc[6] = {"_RT.TGA", "_LF.TGA", "_DN.TGA", "_UP.TGA", "_BK.TGA", "_FR.TGA"};

// Load the model, normalise its first mesh group so the largest coordinate is 3932.16, and load the
// face texture ("<name>.TGA") found by the suffix of the model's textures.
// FUNCTION: LEGORACERS2 0x4e8fc0
void cSkyBox::InitialiseObject()
{
	float x = 0;
	float y = 0;
	float z = 0;
	m_unk0x48->Initialise();
	cObject::InitialiseObject();

	cModel* model = m_unk0x48->m_unk0x08;
	sModelGroup* group = model->FUN_inline_FindGroup(1);
	cRenderGroup* meshes = group ? group->m_meshes : 0;
	cVertexBufferView* buffer = meshes->m_unk0x0c;
	group = model->FUN_inline_FindGroup(1);
	int numMeshes = group ? group->m_numMeshes : 0;

	if (buffer->VTable0x04(0, 0, 0, 0) == 1) {
		buffer->VTable0x4c(0);
		for (int i = 0; i < buffer->VTable0x30(); i++) {
			Vector* v = buffer->VTable0x58();
			if (x < v->m_x) {
				x = v->m_x;
			}
			if (y < v->m_y) {
				y = v->m_y;
			}
			if (z < v->m_z) {
				z = v->m_z;
			}
			buffer->VTable0x50();
		}
		buffer->VTable0x08(0);
	}

	// A max macro: the inner max is evaluated again when it wins.
	float largest = ((x > y) ? x : y) > z ? ((x > y) ? x : y) : z;
	float scale = 3932.16f / largest;

	for (int m = 0; m < numMeshes; m++) {
		group = model->FUN_inline_FindGroup(1);
		meshes = group ? group->m_meshes : 0;
		buffer = meshes[m].m_unk0x0c;
		if (buffer->VTable0x04(0, 0, 0, 0) == 1) {
			buffer->VTable0x4c(0);
			for (int i = 0; i < buffer->VTable0x30(); i++) {
				Vector* v = buffer->VTable0x58();
				v->m_x = scale * v->m_x;
				v->m_y = scale * v->m_y;
				v->m_z = scale * v->m_z;
				buffer->VTable0x50();
			}
			buffer->VTable0x08(1);
		}
	}

	for (int t = 0; t < model->m_resources.NumTextureIndices; t++) {
		cTextureObject* texture = g_renderer->VTable0x114(model->m_resources.GetTexture(t));
		if (texture != 0) {
			char* name = texture->m_name;
			int len = strlen(name);
			if (len > 7) {
				int face;
				for (face = 0; face < 6; face++) {
					if (strcmp(name + len - 7, g_unk0x54afdc[face]) == 0) {
						char path[0x80];
						strcpy(path, name);
						strcpy(path + len - 7, ".TGA");
						m_unk0x58 = g_renderer->LoadTexture(path, 0, -1, 1, 1);
						break;
					}
				}

				if (face < 6) {
					break;
				}
			}
		}
	}

	g_renderer->SetDefaultEnvironmentMap(&model->m_resources, m_unk0x58);
}

// FUNCTION: LEGORACERS2 0x4e9360
void cSkyBox::ShutDownObject()
{
	g_renderer->UnloadTexture(m_unk0x58, 1);
	cObject::ShutDownObject();
	m_unk0x48->ShutDown();
}

// FUNCTION: LEGORACERS2 0x4e9390
void cSkyBox::FUN_004e9390(int p_pos)
{
	m_unk0x48->SetPosition(p_pos);
}

// GLOBAL: LEGORACERS2 0x6844e0
cRegisterSkyBox g_skyBoxFactory = cRegisterSkyBox("cSkyBox");

// GLOBAL: LEGORACERS2 0x54aff4
cObjectFactory* g_unk0x54aff4 = &g_skyBoxFactory;

// FUNCTION: LEGORACERS2 0x4e93d0
cObject* cRegisterSkyBox::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cSkyBox(p_desc);
}
