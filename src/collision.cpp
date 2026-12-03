#include "maths.h"
#include "collision.h"

#include "memmanager.h"

// Compilation unit 0x4f4c30 - 0x4f50c0. 0x4f4c30 (jmp thunk) / 0x4f4c40: compiler-generated
// dynamic initialiser of this unit's copy of DOUBLE_PI (0x6e4e70), from maths.h. Not annotated.
// The virtual functions are not in slot order: slots 6, 5, 4 come first, then the non-virtual
// methods, then slots 1, 2, 3 and 7.

// FUNCTION: LEGORACERS2 0x4f4c50
void ciCollisionSystem::ClearAll()
{
	scNodePtr* node = pPartitioner->m_unk0x08->m_head;
	while (node) {
		scNodePtr* next = node->m_next;
		((sUnk0x4f4c50*) node->m_data)->m_body->Disable();
		node = next;
	}
}

// FUNCTION: LEGORACERS2 0x4f4c80
void ciCollisionSystem::UpdateBox(cCollisionObject* p_body, int p_a, int p_b, int p_c)
{
	if (p_body) {
		p_body->FUN_004d8300(p_a, (const Vector*) p_b, p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4f4ca0
void ciCollisionSystem::UpdatePosition(cCollisionObject* p_body, int p_a, int p_b, int p_c)
{
	if (p_body) {
		p_body->FUN_004d7ff0((const Vector*) p_a, (const Matrix*) p_b, &p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4f4cc0
cUnk0x4fa8f0* ciCollisionSystem::FixUpPointersInternal(cUnk0x4fa8f0* p_buffer)
{
	if (!p_buffer) {
		return 0;
	}

	return p_buffer->Read((int) p_buffer) ? p_buffer : 0;
}

// FUNCTION: LEGORACERS2 0x4f4cf0
cCollisionObject* ciCollisionSystem::AddInternal(int p_model, cUnk0x54* p_owner)
{
	if (p_model) {
		return new cCollisionObject((cCollisionShell*) p_model, p_owner);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4f4d30
cUnk0x4fa8f0* ciCollisionSystem::AddTerrainInternal(int p_source)
{
	if (!p_source) {
		return 0;
	}

	cUnk0x4fa8f0* buffer = (cUnk0x4fa8f0*) cMemorySystem::GetMemorySys()->GetMemory(0x1894, "Creating a new terrain.");
	cCollisionShell* builder = new cCollisionShell(p_source);
	int offset = 0;
	builder->Write((int) buffer, &offset, 0x1894);
	buffer->Read((int) buffer);
	delete builder;
	return buffer;
}

// FUNCTION: LEGORACERS2 0x4f4dc0
int ciCollisionSystem::DeleteInternal(cCollisionObject** p_body)
{
	delete *p_body;
	*p_body = 0;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4f4df0
void ciCollisionSystem::DisableObjectInternal(cCollisionObject* p_body)
{
	if (p_body) {
		p_body->Disable();
	}
}

// FUNCTION: LEGORACERS2 0x4f4e00
void ciCollisionSystem::EnableObjectInternal(cCollisionObject* p_body)
{
	if (p_body) {
		p_body->Enable();
	}
}

// FUNCTION: LEGORACERS2 0x4f4e10
int ciCollisionSystem::FreeMemoryInternal(cUnk0x4fa8f0** p_buffer)
{
	if (*p_buffer) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(*p_buffer);
	}

	*p_buffer = 0;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4f4e40
int ciCollisionSystem::FindCollision(scCollisionManager** p_out)
{
	pPartitioner->Intersect();
	*p_out = pCollisionManager;
	return pCollisionManager->m_count;
}

// FUNCTION: LEGORACERS2 0x4f4e70
int ciCollisionSystem::GetClosestMobiles(Vector* p_centre, float p_radius, int p_a)
{
	return pPartitioner->GetClosestMobiles(p_centre, p_radius, p_a);
}

// FUNCTION: LEGORACERS2 0x4f4e90
int ciCollisionSystem::RayIntersect(Vector* p_start, Vector* p_end, sUnk0x4f53e0* p_result)
{
	return pPartitioner->RayIntersect(p_start, p_end, p_result);
}

// p_v += p_dir * p_scale
inline void FUN_inline_AddScaled(Vector* p_v, const Vector* p_dir, float p_scale)
{
	p_v->m_x += p_scale * p_dir->m_x;
	p_v->m_y += p_scale * p_dir->m_y;
	p_v->m_z += p_scale * p_dir->m_z;
}

// Moves p_object back along p_dir in halving steps (starting at 0.1) and returns the distance.
// The position is restored before returning.
// FUNCTION: LEGORACERS2 0x4f4eb0
float ciCollisionSystem::RestObject(sUnk0x4f4eb0* p_object, Vector* p_dir, float p_epsilon)
{
	if (!p_object) {
		return 0.0f;
	}

	if (p_epsilon < 0.0001f) {
		p_epsilon = 0.0001f;
	}

	Vector* pos = &p_object->m_pos;
	float distance = 0.0f;
	float step = 0.1f;
	Vector saved = *pos;

	while (step >= p_epsilon) {
		if (!FUN_004047a0(p_object)) {
			do {
				distance += step;
				FUN_inline_AddScaled(pos, p_dir, -step);
			} while (!FUN_004047a0(p_object));
		}

		distance -= step;
		FUN_inline_AddScaled(pos, p_dir, -step);
		step *= 0.5f;
	}

	*pos = saved;
	return distance;
}

// FUNCTION: LEGORACERS2 0x4f4ff0
void ciCollisionSystem::GenerateBoundingBoxInternal(cUnk0x4fa8f0** p_shell, int p_a, int p_b, int p_c, int p_d)
{
	scOBox box;
	box.BuildBoundingBox(p_a, p_b, p_c, p_d);

	if (!*p_shell) {
		cUnk0x4fa8f0* shellBuffer =
			(cUnk0x4fa8f0*) cMemorySystem::GetMemorySys()->GetMemory(0x8c, "Creating a new Bounding box shell.");
		cCollisionShell* builder = new cCollisionShell(&box);
		*p_shell = builder;
		p_d = 0;
		builder->Write((int) shellBuffer, &p_d, 0x8c);
		shellBuffer->Read((int) shellBuffer);
		delete *p_shell;
		*p_shell = shellBuffer;
	}
	else {
		(*p_shell)->ResetBoundingBox(&box);
	}
}

// SYNTHETIC: LEGORACERS2 0x4b96d0
// cUnk0x535fc0::`scalar deleting destructor'

// The shared "return 0" function 0x4047a0 (folded; annotated in third_party/strmbase/library_folds.txt).
int ciCollisionSystem::FUN_004047a0(sUnk0x4f4eb0*)
{
	return 0;
}
