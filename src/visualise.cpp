#include "visualise.h"

#include "vizshapes.h"

// PS2 fmemset(void*,int,int) (Visualization Objects.cpp, 144 B): this debug module has its own fill, the
// same hand-written loop as the engine's MemSet (memops.h).
// original: the PC fill value is unsigned - with an int parameter c2 substitutes a constant fill straight
// into the asm (`mov ecx, 0`); the original spills it to a frame slot first, as an unsigned parameter does
// (measured dfx5 2026-12-07: int 75.27/80.31, unsigned 100 on 0x4e83e0 0x4e85a0 0x4e8900 0x4e8a80 0x4e8d60).
static inline void fmemset(void* p_dst, unsigned int p_val, int p_size)
{
	__asm {
		mov edx, p_size
		mov ecx, p_val
		and ecx, 0xff
		mov eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		mov ecx, edx
		mov edi, p_dst
		shr ecx, 2
		jecxz fill_tail
		rep stosd
fill_tail:
		mov ecx, edx
		and ecx, 3
		je fill_done
		rep stosb
fill_done:
	}
}

#include "maths.h"
#include "app.h"

// The thunks at 0x4e83b0, 0x4e83d0, 0x4e8490, ... and the global initialisers behind them are
// compiler-generated.

// The original builds these two (0x4e83e0 and 0x4e85a0) with an identity transform: a zero
// position, the identity rotation (zero-filled, then the diagonal) and a unit scale, all
// temporaries of the initialiser.
struct sVizVec3 : public Vector {
	sVizVec3(float p_v)
	{
		m_x = p_v;
		m_y = p_v;
		m_z = p_v;
	}
};

struct sVizIdentity : public Matrix {
	sVizIdentity()
	{
		fmemset(this, 0, sizeof(Matrix));
		m_m[2][2] = 1.0f;
		m_m[1][1] = 1.0f;
		m_m[0][0] = 1.0f;
	}
};

struct sIdentityTransform : public vzPhysics {
	sIdentityTransform() : vzPhysics(sVizVec3(0.0f), sVizIdentity(), sVizVec3(1.0f)) {}
};

// GLOBAL: LEGORACERS2 0x684400
sIdentityTransform vizPhysics;

// Definition order is the original's initialiser order, not address order.
// GLOBAL: LEGORACERS2 0x6844c4
sColour vizColour(0x80, 0x80, 0x80, 0xff);

// GLOBAL: LEGORACERS2 0x684480
Vector vizCameraPos(0.0f, 0.0f, 0.0f);

// GLOBAL: LEGORACERS2 0x6843e8
int g_unk0x6843e8 = cApplication::GetApp()->GetvizMaxIndices();

// GLOBAL: LEGORACERS2 0x6844a8
int g_unk0x6844a8 = cApplication::GetApp()->GetvizMaxVertices();

// GLOBAL: LEGORACERS2 0x684490
vzVertexPack g_unk0x684490;

// GLOBAL: LEGORACERS2 0x6844b0
vzTrianglePack g_unk0x6844b0;

// GLOBAL: LEGORACERS2 0x684440
sIdentityTransform g_unk0x684440;

// GLOBAL: LEGORACERS2 0x6844a4
sColour g_unk0x6844a4(0x80, 0x80, 0x80, 0xff);

// GLOBAL: LEGORACERS2 0x6843f0
Vector g_unk0x6843f0(0.0f, 0.0f, 0.0f);

// The outline / culling switches and their defaults are four separate ints (PS2 symbol names).
// GLOBAL: LEGORACERS2 0x6844c8
int vizOutline;

// GLOBAL: LEGORACERS2 0x6844cc
int vizCulling;

// GLOBAL: LEGORACERS2 0x6844d4
sVisTarget* g_unk0x6844d4;

// GLOBAL: LEGORACERS2 0x6844d8
int vizDefaultOutline;

// GLOBAL: LEGORACERS2 0x6844dc
int vizDefaultCulling;

// Vertex and index tables for the shapes drawn below (defined elsewhere).
extern void* g_unk0x54baa4;
extern void* g_unk0x54baa8;
extern void* g_unk0x54babc;
extern void* g_unk0x54bac0;
extern int g_unk0x6fc160;
extern int g_unk0x6fc164;
extern int g_unk0x6fc178;
extern int g_unk0x6fc17c;

// FUNCTION: LEGORACERS2 0x4e86b0
int vizEnabled()
{
	return g_unk0x6844d4 != 0;
}

// FUNCTION: LEGORACERS2 0x4e86c0
void vizShutDown(int p_a, int p_b, int p_c)
{
	if (vizEnabled()) {
		g_unk0x684490.FUN_005028d0(p_b, (void*) p_a, p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4e86f0
void vizStartup(int p_a, int p_b, int p_c)
{
	if (vizEnabled()) {
		g_unk0x6844b0.FUN_005028d0(p_b, (void*) p_a, p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4e8720
void vizAddMesh(const Vector& p_pos, const Matrix& p_rot, const Vector& p_scale, int p_unused)
{
	if (vizEnabled()) {
		vzPhysics transform(p_pos, p_rot, p_scale);
		sVisBuffer* buffer = g_unk0x6844d4->m_unk0x0c->m_unk0x10;
		void* vertices = buffer->m_unk0x0c;
		sVisIndexBuffer* indices = buffer->m_unk0x10;

		if (vizOutline) {
			buffer->m_flags |= 6;
		}
		else {
			buffer->m_flags &= 0xfff9;
		}

		g_unk0x684490.FUN_00502a10(vertices);
		g_unk0x6844b0.FUN_00502a10(indices);

		int vertexCount = buffer->m_vertexCount;
		int triangleCount = buffer->m_triangleCount;

		if (g_unk0x684490.Overflow(vertexCount)) {
			cApplication::GetApp()->DisplayStringToWindow("visualisation vertex buffer full");
			return;
		}

		if (g_unk0x6844b0.Overflow(triangleCount)) {
			cApplication::GetApp()->DisplayStringToWindow("visualisation triangle buffer full");
			return;
		}

		g_unk0x684490.Build(vertexCount, vizColour, &vizPhysics, &transform);
		g_unk0x6844b0.Build(vertexCount, triangleCount, 0);
		int addedVertices = g_unk0x684490.m_count;
		int addedTriangles = g_unk0x6844b0.m_count;
		buffer->m_vertexCount = addedVertices + vertexCount;
		buffer->m_triangleCount = addedTriangles + triangleCount;
	}
}

// FUNCTION: LEGORACERS2 0x4e8830
void vizReset()
{
	if (vizEnabled()) {
		vizSetToDefault(1);
		g_unk0x684490.FUN_005028d0(0, 0, 0);
		g_unk0x6844b0.FUN_005028d0(0, 0, 0);

		if (g_unk0x6844d4) {
			sVisBuffer* buffer = g_unk0x6844d4->m_unk0x0c->m_unk0x10;
			sVisIndexBuffer* indices = buffer->m_unk0x10;
			buffer->m_triangleCount = 0;
			buffer->m_vertexCount = 0;
			indices->m_unk0x14 = indices->m_unk0x10;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e8890
void FUN_004e8890(const Vector* p_pos, const Matrix* p_rot, const Vector* p_scale, void* p_vertices, int p_vertexCount, void* p_indices, int p_indexCount, int p_unused)
{
	if (vizEnabled()) {
		vizShutDown((int) p_vertices, p_vertexCount, 0xc);
		vizStartup((int) p_indices, p_indexCount / 3, 6);
		vizAddMesh(*p_pos, *p_rot, *p_scale, p_unused);
		vizShutDown(0, 0, 0);
		vizStartup(0, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4e8900
void FUN_004e8900(Vector* p_dataA, unsigned short* p_dataB, int p_sizeA, int p_sizeB)
{
	vizShutDown((int) p_dataA, p_sizeA, 0xc);
	vizStartup((int) p_dataB, p_sizeB, 6);

	Vector scale;
	scale.m_x = 1.0f;
	scale.m_y = 1.0f;
	scale.m_z = 1.0f;
	Vector pos;
	Matrix identity;
	fmemset(&identity, 0, sizeof(identity));
	identity.m_m[0][0] = identity.m_m[1][1] = identity.m_m[2][2] = 1.0f;
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	vizAddMesh(pos, identity, scale, 0);
	vizShutDown(0, 0, 0);
	vizStartup(0, 0, 0);
}

// FUNCTION: LEGORACERS2 0x4e89e0
void vizAddCylinder(const Vector& p_pos, const Vector& p_dir, float p_radius, float p_height)
{
	if (vizEnabled()) {
		Vector scale;
		scale.m_x = p_radius;
		scale.m_y = p_height;
		scale.m_z = p_radius;
		Vector up;
		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		Matrix rot;
		rot.CreateReorientationMatrix(up, p_dir);
		int visible = vizCameraInCylinder(p_pos, p_dir, p_radius, p_height);
		FUN_004e8890(&p_pos, &rot, &scale, g_unk0x54baa4, g_unk0x6fc160, g_unk0x54baa8, g_unk0x6fc164, visible);
	}
}

// FUNCTION: LEGORACERS2 0x4e8a80
void vizAddSphere(const Vector& p_pos, float p_radius)
{
	if (vizEnabled()) {
		Matrix identity;
		fmemset(&identity, 0, sizeof(identity));
		identity.m_m[0][0] = identity.m_m[1][1] = identity.m_m[2][2] = 1.0f;
		Vector scale;
		scale.m_x = p_radius;
		scale.m_y = p_radius;
		scale.m_z = p_radius;
		int visible = vizCameraInSphere(p_pos, p_radius);
		FUN_004e8890(&p_pos, &identity, &scale, g_unk0x54babc, g_unk0x6fc178, g_unk0x54bac0, g_unk0x6fc17c, visible);
	}
}

// FUNCTION: LEGORACERS2 0x4e8b40
void vizSetColour(const cRGBA& p_colour)
{
	if (vizEnabled()) {
		vizColour = p_colour;
	}
}

// FUNCTION: LEGORACERS2 0x4e8b60
void vizSetOutline(int p_flag)
{
	if (vizEnabled()) {
		vizOutline = p_flag;
	}
}

// FUNCTION: LEGORACERS2 0x4e8b80
void vizSetToDefault(int p_flag)
{
	if (vizEnabled()) {
		vizPhysics = g_unk0x684440;
		vizOutline = vizDefaultOutline;
		vizColour = g_unk0x6844a4;
		vizCulling = vizDefaultCulling;

		if (p_flag) {
			vizCameraPos = g_unk0x6843f0;
			vizCulling = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e8c00
int vizCameraInCylinder(const Vector& p_pos, const Vector& p_dir, float p_radius, float p_height)
{
	if (p_radius >= 0.0001f && p_height >= 0.0001f) {
		Vector pos = p_pos;
		Quaternion rot;
		*(Vector*) &rot = p_dir;
		rot.m_w = 1.0f;
		rot.Normalise();

		Matrix rotMatrix;
		rotMatrix = rot;
		vizPhysics.Transform(pos, rotMatrix);

		Vector local = vizCameraPos;
		Vector scale;
		scale.m_x = p_radius;
		scale.m_y = p_height;
		scale.m_z = p_radius;
		vzPhysics transform(pos, rotMatrix, scale);
		transform.InverseTransform(local);

		if (local.m_y >= 0.0f && local.m_y <= 1.0f && local.m_x * local.m_x + local.m_z * local.m_z <= 1.0f) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4e8d60
int vizCameraInSphere(const Vector& p_pos, float p_radius)
{
	if (p_radius >= 0.0001f) {
		Vector pos = p_pos;
		vizPhysics.Transform(&pos);

		Vector local = vizCameraPos;
		Vector scale;
		scale.m_x = p_radius;
		scale.m_y = p_radius;
		scale.m_z = p_radius;
		Matrix identity;
		fmemset(&identity, 0, sizeof(identity));
		identity.m_m[0][0] = identity.m_m[1][1] = identity.m_m[2][2] = 1.0f;
		vzPhysics transform(pos, identity, scale);
		transform.InverseTransform(local);

		if (local.m_x * local.m_x + local.m_y * local.m_y + local.m_z * local.m_z <= 1.0f) {
			return 1;
		}
	}

	return 0;
}
