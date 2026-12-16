#ifndef MODEL_H
#define MODEL_H

// Models (.MD2 files, magic "MDL2") and the model cache. One compilation unit, 0x4a7230 - 0x4a9840:
// model.cpp holds the head (0x4a7230 - 0x4a8140, model unit worker) and the tail from 0x4a8e70
// (model resources worker); the gap 0x4a8140 - 0x4a8e70 is not decompiled yet.

#include "renderer.h"
#include "maths.h"

class cFile;
class cModel;
class cCollisionShell;
typedef cCollisionShell cUnk0x4fa8f0;

// PS2 eGeometryDetail (cDetailLevel::Type).
enum eGeometryDetail {
	tGeometryFirstLevel = 0,
	tGeometrySubdivisionDetail = 0,
	tGeometryNormalDetail = 1,
	tGeometryReducedDetail = 2,
	tGeometrySortedDetail = 3,
	tGeometryNumLevels = 4
};

// SIZE 0x14
struct sModelGroup {
	// Header inline (PS2 cDetailLevel::cDetailLevel() is multidef; on PC its refused copy sits between the cRenderGroup ctor
	// and CalculateCircular COMDATs after ReadModel = definition order of refused inlines, op89).
	// FUNCTION: LEGORACERS2 0x4a8ec0
	sModelGroup() : m_numMeshes(0), m_pPositions(0), m_meshes(0) {}
	void Delete();

	eGeometryDetail m_type; // 0x00 PS2 cDetailLevel::Type
	int m_maxEdgeLength;        // 0x04
	int m_numMeshes;      // 0x08
	Vector* m_pPositions;     // 0x0c per-mesh offsets
	cRenderGroup* m_meshes; // 0x10

	// PS2 cDetailLevel::GetRenderGroups() (Visualization Objects.cpp); op63, was spline.cpp's file-local copy.
	cRenderGroup* GetRenderGroups() { return m_meshes; }
};

// Bounding box: the 8 corners, their centre and radius. Name and layout: PS2 DWARF cBoundingBox.
// SIZE 0x74
struct cBoundingBox {
	cBoundingBox() : m_circular(1), m_radius(0) {}
	// No PS2 symbol (a one-line getter is inlined everywhere); the radius is copied box to box through the FPU.
	float GetRadius() const { return m_radius; }
	int IsCircular() const { return m_circular; }
	inline void SetFromBox(const Vector& p_min, const Vector& p_max, const Matrix& p_matrix, const Vector& p_translation); // model.cpp (op64 UNSURE-NAME)
	// The smallest and largest corner coordinates of the box (the loop of CalculateCircular; also used by
	// cCarBrickManager::InitialiseBody). One definition for both sites. UNSURE-NAME: no PS2 symbol (MW inlines it).
	void GetExtents(Vector& p_min, Vector& p_max) const  // HELPER-FIT
	{
		p_min.m_x = 2147483648.0f;
		p_min.m_y = 2147483648.0f;
		p_min.m_z = 2147483648.0f;
		p_max.m_x = -2147483648.0f;
		p_max.m_y = -2147483648.0f;
		p_max.m_z = -2147483648.0f;
		for (int i = 0; i < 8; i++) {
			p_min.Min(m_corners[i]);
			p_max.Max(m_corners[i]);
		}
	}
	// FUNCTION: LEGORACERS2 0x4a8ed0
	void CalculateCircular()
	{
		m_circular = 1;

		Vector min;
		Vector max;
		GetExtents(min, max);

		float dx = max.m_x - min.m_x;
		float dz = max.m_z - min.m_z;

		if (dx < dz) {
			if (dz > 0.0f && dx / dz > 0.5f) {
				m_circular = 0;
			}
		}
		else if (dx > 0.0f && dz / dx > 0.5f) {
			m_circular = 0;
		}
	}

	Vector m_corners[8]; // 0x00
	int m_circular;      // 0x60 PS2 cBoundingBox::Circular; cleared when the box is flat (x/z extents differ by more than 2x)
	Vector m_centre;     // 0x64
	float m_radius;     // 0x70
};

// Shadow data of a model, see 0x4c5bb0 (which builds one with the same inline constructor).
// SIZE 0x38
class sShadowInfo {
public:
	sShadowInfo()
		: m_pEdges(0), m_pNormals(0), m_numEdges(0), m_numNormals(0), m_visible(1), m_width(1.0f), m_length(1.0f),
		  m_offset(0.0f), m_unk0x20(0.0f), m_unk0x24(0.0f), m_textureIndex(-1), m_projected(0), m_volumes(0), m_instance(0)
	{
	}

	sShadowInfo* operator=(const sShadowInfo& p_other); // copy, shadow unit
	void SetDimensions(cBoundingBox& p_bounds, float p_a, float p_b); // fit the projected shadow to the bounds
	void SetNoOffset();                                            // clear the centre
	void GetCorners(Vector* p_out);                                // the four corners of the projected shadow

	char* m_pEdges; // 0x00 edges (sShadowEdge, 0x24 bytes each), "Shadow edge info"
	char* m_pNormals; // 0x04 face normals (Vector each), "Shadow face info"
	int m_numEdges;   // 0x08 edge count
	int m_numNormals;   // 0x0c face count
	int m_visible;   // 0x10 shadow enabled
	float m_width; // 0x14 half width of the projected shadow
	float m_length; // 0x18 half depth of the projected shadow
	float m_offset; // 0x1c centre x (float: x87 uses in 0x4c7740 / 0x4c75d0, typeaudit ta2)
	float m_unk0x20; // 0x20 centre y
	float m_unk0x24; // 0x24 centre z PS2? Corners
	int m_textureIndex;   // 0x28 texture id, -1 = the renderer's default
	unsigned int m_projected; // 0x2c bit per user: the texture was loaded for that user
	unsigned int m_volumes; // 0x30 bit per user: that user owns the edge / face data
	int m_instance;   // 0x34 number of users
};

// One entry of a skin's blend vertex table: the lookup array (one 16-bit index per blend) and
// the vector positions. Names after the allocation tags.
// SIZE 0x0c
struct sBlendVertex {
	int m_count;              // 0x00
	short* m_lookup;          // 0x04 "BlendVertex lookup array"
	Vector* m_positions;       // 0x08 "Vector positions"
};

// Bones of the skeleton that owns a skin (0x4e8090, 0x4f5dd0 read them).
// SIZE 0x48
struct sSkinBone {
	char m_unk0x00[0x2c]; // 0x00
	Quaternion m_rot;          // 0x2c
	Vector m_pos;          // 0x3c
};

struct sSkinOwner {
	char m_unk0x00[0x190]; // 0x00
	int m_numBones;        // 0x190
	sSkinBone* m_bones;    // 0x194
};

// One bone influence: a position in the bone's space and its weight (1/256 units).
// SIZE 0x10
struct sSkinInfluence {
	float m_x;      // 0x00
	float m_y;      // 0x04
	float m_z;      // 0x08
	short m_weight; // 0x0c
	short m_bone;   // 0x0e
};

// One vertex of the skin ("blend vertices" data).
// SIZE 0x30
struct sSkinVertex {
	sSkinInfluence m_inf[2]; // 0x00
	float m_out[3];          // 0x20 the skinned position
	short m_count;           // 0x2c number of influences
	short m_unk0x2e;         // 0x2e cleared
};

// Skin of a model (the "SKN0" chunk), 0x20 bytes. Unit 0x4e7ef0 (blendvertices.cpp). The name is
// a guess.
// SIZE 0x20
class cRenderSkin {
public:
	cRenderSkin(cModel* p_model, cFile& p_file);
	~cRenderSkin();
	void ProcessBlendVertices();
	void UpdateModel();

	sSkinOwner* m_unk0x00;    // 0x00 the skeleton
	cModel* m_model;          // 0x04
	int m_unk0x08;            // 0x08
	int m_unk0x0c;            // 0x0c number of sSkinVertex in m_blend
	int m_numVertices;        // 0x10 number of meshes (entries of m_vertices)
	int m_unk0x14;            // 0x14
	void* m_blend;            // 0x18 "blend vertices"
	sBlendVertex* m_vertices; // 0x1c
};

// Two lists of resource ids sharing one allocation ("Model resources").
// SIZE 0x08
struct cModelResources {
	cModelResources() : m_ids(0), NumTextureIndices(0), m_count1(0) {}

	void Initialise(int p_count0, int p_count1);
	void Shutdown();
	void UnloadResources();
	void Reset();
	int GetTexture(int p_index) const;
	int GetMaterial(int p_index) const;
	void SetTexture(int p_index, int p_id);
	void SetMaterial(int p_index, int p_id);

	short* m_ids;   // 0x00
	short NumTextureIndices; // 0x04
	short m_count1; // 0x06
};

// The instance of a model in the world (cObject::m_unk0x48), as far as this unit uses it. Its
// class (cRenderObject in stubs.h) is not decompiled yet.
class cUnk0x48Sub {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
};

struct sUnk0x48Flags {
	unsigned int m_unk0 : 3;
	unsigned int m_visible : 1; // 0x08
	unsigned int m_unk4 : 1;    // 0x10
};

// The lights chosen for a placed object by the renderer's SetupLights (slot 0x3c): a mask of the lights
// that are on (-1 = not chosen yet) and the direction the lighting comes from. PS2 cActiveLights (DWARF:
// LightMask, GlobalDirection). Its constructor is inline; the out-of-line copy 0x43b880 is called where
// the nested inline share runs out (0x43b550).
// SIZE 0x10
struct cActiveLights {
	// FUNCTION: LEGORACERS2 0x43b880
	cActiveLights() : m_lightMask(-1), m_globalDirection(0.0f, 0.0f, 0.0f) {}

	unsigned int m_lightMask;  // 0x00
	Vector m_globalDirection; // 0x04
};

class cUnk0x48View {
public:
	Vector FUN_inline_Offset(const Vector* p_offset)
	{
		Vector result;
		result.m_x = m_pos.m_x;
		result.m_x += p_offset->m_x;
		result.m_y = p_offset->m_y + m_pos.m_y;
		result.m_z = p_offset->m_z + m_pos.m_z;
		return result;
	}

	int m_unk0x00;             // 0x00
	cUnk0x48Sub* m_unk0x04;    // 0x04
	cModel* m_model;           // 0x08
	char m_unk0x0c[0x80];      // 0x0c
	Quaternion m_rot;               // 0x8c
	Vector m_pos;               // 0x9c
	int m_unk0xa8;             // 0xa8 material override, -1 = none
	cTextureBlend m_unk0xac;        // 0xac layer override, m_unk0x00 == -1 = none
	sUnk0x48Flags m_unk0xb4;   // 0xb4
	float m_unk0xb8;           // 0xb8
	float m_unk0xbc;           // 0xbc distance to the camera?
	int m_unk0xc0;             // 0xc0 opacity (float), 0 = opaque
	char m_unk0xc4[0x0c];      // 0xc4
	int m_unk0xd0;             // 0xd0
	cActiveLights m_unk0xd4;   // 0xd4 active lights
};

// SIZE 0x48
class cModel {
public:
	cModel()
		: m_magic(0x324c444d), m_globalLight(0), m_radius(0), m_groups(0), m_pSortedDetail(0), m_bounds(0), m_pRenderSkin(0),
		  m_pPlatformSpecificGeometry(0), m_numGroups(0), m_allowFading(1), m_shadow(0), m_pCollData(0), m_collDataLen(0)
	{
	}
	~cModel();

	// Visibility and z-order tests of one instance. Both pass a float by value (the original copies it through a
	// stack slot at each site), so they were inline members; no PS2 symbol (MW inlines them). UNSURE-NAME
	int IsVisible(float p_radius, const Vector* p_pos) const;
	int GetZOrder(float p_dist);
	void Render(cRenderObject& p_inst);
	void RenderDirectly(cRenderObject& p_obj) const; // PS2 RenderDirectly(cRenderObject&) const
	void ResetCollData(cUnk0x4fa8f0* p_data, unsigned int p_size);
	static cModel* Read(const char* p_name, int p_collision, int p_unique, int p_unk); // PS2? cModel::Read

	// Mip selection (PS2 cModel statics, LR2.MAP Models.cpp; set by cRenderer::SetOptions). PS2 MAX_RADIUS is
	// declared as there; PC code takes 25.0 from the shared constant pool, so no definition here.
	static const float MAX_RADIUS;
	static float MipScreenSize; // instances whose screen size is below it draw their second group
	static int NoMipping;       // 1: the lowest detail levels (radius > 25 still uses the far group)
	int ReadCollisionData(cFile& p_file, unsigned int p_tag, int p_size);
	void ReadModel(const char* p_name, cFile& p_file, int p_unique, int p_unk);
	inline void ReadGeometry(cFile* file, int& geoTag, int& streamed, int p_unique, int& totalVertices, int& totalMeshes);
	inline void SetBounds(const struct sModelBoundsRecord& p_box, float p_angle);
	void FinaliseRenderGroups();
	cModel& operator=(const cModel& p_other);
	void ReplaceTexture(int p_old, int p_new);
	void SetShadowable(int p_a, const char* p_b, int p_c);
	void RenderShadowVolume(cRenderObject& p_instance) const;
	sModelGroup* FUN_inline_FindGroup(int p_type)
	{
		for (int i = 0; i < m_numGroups; i++) {
			if (m_groups[i].m_type == p_type) {
				return &m_groups[i];
			}
		}

		return 0;
	}
	void ProduceShadowInfo(int p_a, const char* p_b);                              // shadow unit
	void DeleteShadowInfo();                                              // shadow unit
	void BuildShadowVolume(cRenderObject& p_inst) const;                              // draw the shadow volume, shadow unit
	void ReadShadowInfo(cFile& p_file, unsigned int p_tag, int p_size); // "SHA0" chunk, shadow unit
	// Bounding radius setter. Not in the PS2 symbols (always inlined); 0x4b5a60 copies its constant through the
	// FPU (rule X58), so the original stored it through a float parameter.
	void FUN_inline_SetRadius(float p_radius) { m_radius = p_radius; }
	float GetRadius() const { return m_radius; } // op63 (modelinstance.cpp's file-local copy); no PS2 symbol. UNSURE-NAME
	// Allocates p_count groups, the first one of type 1 (op63: file-local copies in aitrack.cpp and spline.cpp; no PS2
	// symbol). UNSURE-NAME
	void SetNumGroups(int p_count)
	{
		m_numGroups = p_count;
		m_groups = new sModelGroup[p_count];
		m_groups[0].m_type = tGeometryNormalDetail;
	}
	// Allocates p_count groups numbered 1..p_count; m_numGroups is not stored (op90). The shared idiom of ReadModel and
	// operator= (one count load, new[], numbering loop). Both originals refuse the sModelGroup ctor inside an INLINED
	// vector constructor iterator, which needs the new[] in a nested inline body: flat, operator='s earlier
	// cBoundingBox iterator (share >= 49) and the later refused ctor (share < 41) contradict for any budget (c2replay
	// force --inltrace). No PS2 symbol (always inlined; PS2-SILENT). UNSURE-NAME
	void FUN_inline_AllocGroups(int p_count)
	{
		m_groups = new sModelGroup[p_count];
		for (int i = 0; i < p_count; i++) {
			m_groups[i].m_type = (eGeometryDetail) (i + 1);
		}
	}
	sModelGroup* GetGroups() const { return m_groups; } // op63 (spline.cpp's file-local copy); const: operator= reads p_other through it (op117). UNSURE-NAME

	unsigned int m_magic;                // 0x00 "MDL2"
	int m_globalLight;               // 0x04
	float m_radius;              // 0x08
	sModelGroup* m_groups;       // 0x0c
	sModelGroup* m_pSortedDetail;      // 0x10 replaces m_groups when drawing translucent
	cBoundingBox* m_bounds;      // 0x14
	cRenderSkin* m_pRenderSkin;     // 0x18
	int m_pPlatformSpecificGeometry;               // 0x1c
	int m_numGroups;             // 0x20
	int m_allowFading;               // 0x24
	sShadowInfo* m_shadow;          // 0x28
	cModelResources m_resources; // 0x2c
	int m_unitInertiaTensor;               // 0x34
	int m_unk0x38;               // 0x38
	int m_unk0x3c;               // 0x3c
	cUnk0x4fa8f0* m_pCollData;     // 0x40 collision data
	unsigned int m_collDataLen;      // 0x44 collision data size
	void CalculateBoundingBox(Vector& p_min, Vector& p_max, Vector& p_centre, float& p_radius); // PS2, unreferenced (no PC code) (hdr28)
	void FindSupportVertex(const Vector& p_dir, Vector& p_out) const; // PS2, unreferenced (no PC code) (hdr28)
	void ReplaceTexture(const char* p_old, const char* p_new); // PS2, unreferenced (no PC code) (hdr28)
	void WriteShadowInfo(cFile& p_file); // PS2, unreferenced (no PC code) (hdr28)
};

// One loaded model and the name it was loaded under.
// SIZE 0x88
struct sModelCacheEntry {
	int IsModelSame(const char* p_name);
	void StoreNewRecord(cModel* p_model, const char* p_name);

	void FUN_inline_Clear()
	{
		m_model = 0;
		m_refCount = 0;
	}

	cModel* m_model;         // 0x00
	char m_name[0x80];       // 0x04
	unsigned int m_refCount; // 0x84
};

// Cache of loaded models, shared by name and reference counted. The name is a guess.
class cModelCache {
public:
	cModelCache()
	{
		m_count = 0;
		for (int i = 0; i < 0x200; i++) {
			m_entries[i].m_model = 0;
			m_entries[i].m_refCount = 0;
		}
	}

	cModel* GetLoadedModelPointer(const char* p_name);
	void StoreNewModel(cModel* p_model, const char* p_name);
	int DeleteModel(cModel* p_model);
	void AddNewReference(cModel* p_model);

	unsigned int m_count;              // 0x00
	sModelCacheEntry m_entries[0x200]; // 0x04
};

extern cModelCache ModelTracker;


#endif // MODEL_H
