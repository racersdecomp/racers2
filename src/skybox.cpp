#include "skybox.h"

#include "modelinstance.h"

// A quaternion built from a vector part and w (the original builds the identity placement from
// zero-vector temporaries).

// The sky box's object description: the sInitCObject head, then the model file name at 0x34 (the
// original passes that address as the sFileName& of CreateRenderObject).
struct sInitSkyBox : public sInitCObject {
	sFileName m_model; // 0x34
};

// FUNCTION: LEGORACERS2 0x4e8ea0
cSkyBox::cSkyBox(sObjectDesc* p_desc) : cObject(tSkyBox, p_desc, 0), m_unk0x58(-1)
{
	if (!GetControl().GetEditorSleepAll()) {
		gpRenderer->SetSkyBoxClearsZBuffer(1);
	}

	sInitSkyBox* desc = (sInitSkyBox*) p_desc;
	Quaternion rot(Vector(0, 0, 0), 1.0f);
	CreateRenderObject(desc->m_model, &Vector(0, 0, 0), &rot, 1);
}

// SYNTHETIC: LEGORACERS2 0x4e8f60
// cSkyBox::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4e8f80
cSkyBox::~cSkyBox()
{
	if (!GetControl().GetEditorSleepAll()) {
		gpRenderer->SetSkyBoxClearsZBuffer(0);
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
	m_pRenderObject->Initialise();
	cObject::InitialiseObject();

	cModel* model = m_pRenderObject->m_pModel;
	sModelGroup* group = model->FUN_inline_FindGroup(1);
	cRenderGroup* meshes = group ? group->m_meshes : 0;
	cVertexBuffer* buffer = meshes->m_pVertexBuffer;
	group = model->FUN_inline_FindGroup(1);
	int numMeshes = group ? group->m_numMeshes : 0;

	if (buffer->Open(0, 0, 0, 0) == 1) {
		buffer->SetVertex(0);
		for (int i = 0; i < buffer->GetNumVertices(); i++) {
			Vector* v = buffer->GetVector();
			if (x < v->m_x) {
				x = v->m_x;
			}
			if (y < v->m_y) {
				y = v->m_y;
			}
			if (z < v->m_z) {
				z = v->m_z;
			}
			buffer->SetNextVertex();
		}
		buffer->Close(0);
	}

	// A max macro: the inner max is evaluated again when it wins.
	float largest = ((x > y) ? x : y) > z ? ((x > y) ? x : y) : z;
	float scale = 3932.16f / largest;

	for (int m = 0; m < numMeshes; m++) {
		group = model->FUN_inline_FindGroup(1);
		meshes = group ? group->m_meshes : 0;
		buffer = meshes[m].m_pVertexBuffer;
		if (buffer->Open(0, 0, 0, 0) == 1) {
			buffer->SetVertex(0);
			for (int i = 0; i < buffer->GetNumVertices(); i++) {
				Vector* v = buffer->GetVector();
				v->m_x = scale * v->m_x;
				v->m_y = scale * v->m_y;
				v->m_z = scale * v->m_z;
				buffer->SetNextVertex();
			}
			buffer->Close(1);
		}
	}

	for (int t = 0; t < model->m_resources.NumTextureIndices; t++) {
		cTextureObject* texture = (cTextureObject*) gpRenderer->GetTexture(model->m_resources.GetTexture(t));
		if (texture != 0) {
			char* name = texture->m_name;
			int len = strlen(name);
			name += len; // the name pointer moves to its end (A3)
			if (len > 7) {
				int face;
				for (face = 0; face < 6; face++) {
					if (strcmp(name - 7, g_unk0x54afdc[face]) == 0) {
						char path[0x80];
						strcpy(path, name - len);
						strcpy(path + len - 7, ".TGA");
						m_unk0x58 = gpRenderer->LoadTexture(path, 0, -1, 1, 1);
						break;
					}
				}

				if (face < 6) {
					break;
				}
			}
		}
	}

	gpRenderer->SetDefaultEnvironmentMap(model->m_resources, m_unk0x58);
}

// FUNCTION: LEGORACERS2 0x4e9360
void cSkyBox::ShutDownObject()
{
	gpRenderer->UnloadTexture(m_unk0x58, 1);
	cObject::ShutDownObject();
	m_pRenderObject->ShutDown();
}

// FUNCTION: LEGORACERS2 0x4e9390
void cSkyBox::SetPosition(const Vector& p_pos)
{
	m_pRenderObject->SetPosition(p_pos);
}

// GLOBAL: LEGORACERS2 0x6844e0
cRegisterSkyBox g_skyBoxFactory = cRegisterSkyBox("cSkyBox");

// GLOBAL: LEGORACERS2 0x54aff4
cObjectFactory* g_unk0x54aff4 = &g_skyBoxFactory;

