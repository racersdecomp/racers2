#ifndef SCLIST32_H
#define SCLIST32_H

#include "maths.h"
#include "ptrlist.h"

// Collision broad phase (0x507790 - 0x508490): sweep-and-prune lists sorted along x and z and the
// overlapping-pair lists (scList32, named by its allocation tag "New scList32."). Other names
// are guesses.

class cCollisionObject; // collision body (collisionbody.h)
class scInfoList; // collisionworld.h

class cAtomPhysics; // atomphysics.h: what a collision body's m_owner (0x34) points at; the mobile queries collect these

// UNSURE-NAME: the special values of scPartitionerInfo::m_type (the body's physics group). Positive values are
// mobile group ids. Frozen / Pathed are set by cObject::UpdateCollObjectPosition, Wheel by the car; no setter of -3 is
// decompiled: a pair with it reports a contact without a shape test (scCollisionManager::Intersect).
enum ePhysicsGroup {
	tPhysicsGroupWheel = -4,
	tPhysicsGroupAlwaysHit = -3,
	tPhysicsGroupPathed = -2,
	tPhysicsGroupFrozen = -1,
	tPhysicsGroupStatic = 0
};

// Entry kept in the collision lists (the data of their nodes): a body's link into the collision
// world (cCollisionObject::m_unk0x3c), or a query volume (0x4fb4d0 - 0x4fb7d0).
// SIZE 0x34
struct scPartitionerInfo {
	scPartitionerInfo(cCollisionObject* p_owner);                 // 0x4fb4f0
	scPartitionerInfo(const Vector& p_a, const Vector& p_b);     // 0x4fb550 (box from two corners?)
	scPartitionerInfo(const Vector& p_centre, float p_radius);  // 0x4fb610 (sphere)
	~scPartitionerInfo();                                      // 0x4fb680 (jmp to 0x4fb690)

	void Disable(); // remove
	void CalculateBoundingSquare(); // bounds from the body
	void Enable(); // insert
	void SetGroup(const int* p_flag); // PS2? scPartitionerInfo::Update
	void Update();

	// Which entry types may collide, indexed by m_type + 4 (types outside -4..1 are clamped).
	int CanCollide(scPartitionerInfo* p_other) const
	{
		static const int CollideTable[6][6] = {
			{0, 0, 1, 0, 1, 0},
			{0, 0, 0, 1, 0, 1},
			{1, 0, 0, 1, 0, 1},
			{0, 1, 1, 0, 0, 1},
			{1, 0, 0, 0, 0, 1},
			{0, 1, 1, 1, 1, 1},
		};

		if (m_type == p_other->m_type) {
			return 0;
		}

		int a = m_type;
		int b = p_other->m_type;
		if (a < -4) {
			a = -4;
		}
		else if (a > 1) {
			a = 1;
		}

		if (b < -4) {
			b = -4;
		}
		else if (b > 1) {
			b = 1;
		}

		return CollideTable[a + 4][b + 4];
	}

	cCollisionObject* m_body;   // 0x00
	int m_type;             // 0x04 -4..1 index the pair table; -1, -2 and -3 are not put in the grid
	int m_index;            // 0x08 index in the owning list's pool
	int m_cellX0;           // 0x0c grid cells covered, set by scPartitionerStatic
	int m_cellX1;           // 0x10
	int m_cellZ0;           // 0x14
	int m_cellZ1;           // 0x18
	float m_minX;           // 0x1c
	float m_minZ;           // 0x20
	float m_maxX;           // 0x24
	float m_maxZ;           // 0x28
	scNodePtr* m_nodeX;     // 0x2c node in scXSpanList
	scNodePtr* m_nodeZ;     // 0x30 node in scZSpanList
	void Map(const Vector&, float, int); // PS2 (no PC body; return type assumed)
};

// Two 16-bit indices packed into one key, the smaller one in the low half.
// SIZE 0x04
struct sIdPair {
	sIdPair();                         // 0x5077b0
	sIdPair(int p_key);                // 0x5077c0
	sIdPair(int p_a, int p_b);         // 0x5077e0
	int operator<(const sIdPair& p_other);   // 0x507800
	int operator>=(const sIdPair& p_other);  // 0x507830
	int operator==(const sIdPair& p_other);  // 0x507860
	int GetLo();                       // 0x507890
	int GetHi();                       // 0x5078a0
	int GetKey() const;                // 0x5078b0
	void SetKey(int p_key);            // folded into 0x47c260 (cScriptActor::SetSkeleton), see sclist32.cpp

	union {
		struct {
			unsigned short m_lo; // 0x00
			unsigned short m_hi; // 0x02
		};
		int m_key; // 0x00 both halves as one key
	};
};

// SIZE 0x08
struct sScEntry {
	int m_value; // 0x00
	int m_next;  // 0x04 index of the next entry; 0xffff ends the list
};

// Sorted list of 32-bit values in a fixed array, linked by index. The head link is the m_next of
// the dummy entry at offset 0, so the list itself can serve as the "previous entry" of the first.
// SIZE 0x20
class scList32 {
public:
	scList32(int p_capacity, scInfoList* p_owner);   // 0x5078c0
	int Add(int p_a, int p_b);                            // 0x507910
	int FUN_00507a00(int p_a, int p_b);                   // may the two entries collide
	void Intersect(const scList32& p_other) const;                 // contacts for pairs in both lists
	cCollisionObject* GetBody(int p_index) const;           // 0x507bc0
	scPartitionerInfo* GetEntry(int p_index);               // 0x507bd0
	int InsertItem(int p_key, sScEntry*& p_node); // PS2 only (no PC body); returns 0/1; scNode32 = sScEntry (same 8-byte layout) HDR-4

	// Add p_key in order; returns 0 when full (or a duplicate in a unique list). PS2 InsertItem below is this body
	// with the walk cursor passed by reference (op183: that form costs a register swap in Add). Each arm (empty list / walk)
	// stores the key and returns by itself.
	int FUN_inline_Insert(int p_key)
	{
		int value;
		int count = m_count;
		sScEntry* prev = &m_head;

		if (count == 0) {
			if (m_capacity <= 0) {
				return 0;
			}

			int next = m_head.m_next;
			m_head.m_next = 0;
			m_entries[0].m_next = next;
			m_entries[m_count].m_value = p_key;
			m_count++;
			return 1;
		}
		else {
			sScEntry* entry = &m_entries[m_head.m_next];
			while (entry != m_end) {
				value = entry->m_value;
				if (value >= p_key) {
					break;
				}

				entry = &m_entries[entry->m_next];
				prev = &m_entries[prev->m_next];
			}

			if (value == p_key && m_unique) {
				return 0;
			}

			if (count >= m_capacity) {
				return 0;
			}

			int next = prev->m_next;
			prev->m_next = count;
			m_entries[m_count].m_next = next;
			m_entries[m_count].m_value = p_key;
			m_count++;
			return 1;
		}
	}

	void Clear()
	{
		m_count = 0;
		m_head.m_next = 0xffff;
	}

	sScEntry m_head;           // 0x00 only m_next is used
	sScEntry* m_entries;       // 0x08
	sScEntry* m_end;           // 0x0c &m_entries[0xffff]
	int m_count;               // 0x10
	int m_capacity;            // 0x14
	int m_unique;              // 0x18 reject duplicates
	scInfoList* m_owner;   // 0x1c
};

// Shared part of the two sweep lists (no vtable of its own).
class __declspec(novtable) cAxisList : public scListPtr {
public:
	cAxisList(scNodeBuffer* p_pool) : scListPtr(p_pool, 0) {}

	int FUN_00507c20(scNodePtr* p_a, scNodePtr* p_b); // may the two entries collide
	int GetIndex(scNodePtr* p_node);                  // 0x507d00

	scInfoList* m_owner; // 0x10
};

// Entries sorted by m_minX.
// SIZE 0x14
// VTABLE: LEGORACERS2 0x5375cc
class scXSpanList : public cAxisList {
public:
	scXSpanList(scInfoList* p_owner, scNodeBuffer* p_pool); // 0x507be0
	float GetMin(scNodePtr* p_node);                     // 0x507c10
	float GetMax(scNodePtr* p_node);                     // 0x507c90
	void FUN_00507ef0(scList32* p_pairs);                // collect overlapping pairs
	void Update(scNodePtr* p_node);                      // 0x508010
	int Query(scPartitionerInfo* p_box, cAtomPhysics** p_out, int p_max); // 0x508290
	scNodePtr* Add(scPartitionerInfo* p_entry);            // 0x508330
	int CanCollide(scNodePtr*, scNodePtr*); // PS2 (no PC body; return type assumed)
	int GetInfoTag(scNodePtr*); // PS2 (no PC body; return type assumed)
	int GetXmax(scNodePtr*); // PS2 (no PC body; return type assumed)
	int GetXmin(scNodePtr*); // PS2 (no PC body; return type assumed)
	void Intersect(scPartitionerInfo*, int*, int); // PS2 (no PC body; return type assumed)
	int Remove(scNodePtr* p_node); // 0x507ca0 (folded); PS2 tail-calls scListPtr::Remove(scNodePtr*), our RemoveNode
};

// Entries sorted by m_minZ.
// SIZE 0x14
// VTABLE: LEGORACERS2 0x5375d4
class scZSpanList : public cAxisList {
public:
	scZSpanList(scInfoList* p_owner, scNodeBuffer* p_pool); // 0x507cb0
	float GetMin(scNodePtr* p_node);                     // 0x507ce0
	float GetMax(scNodePtr* p_node);                     // 0x507cf0
	void FUN_00507f80(scList32* p_pairs);                // collect overlapping pairs
	void Update(scNodePtr* p_node);                      // 0x508100
	int Query(scPartitionerInfo* p_box, cAtomPhysics** p_out, int p_max); // 0x5081f0
	scNodePtr* Add(scPartitionerInfo* p_entry);            // 0x5083e0
	int CanCollide(scNodePtr*, scNodePtr*); // PS2 (no PC body; return type assumed)
	int GetInfoTag(scNodePtr*); // PS2 (no PC body; return type assumed)
	int GetZmax(scNodePtr*); // PS2 (no PC body; return type assumed)
	int GetZmin(scNodePtr*); // PS2 (no PC body; return type assumed)
	void Intersect(scPartitionerInfo*, int*, int); // PS2 (no PC body; return type assumed)
	int Remove(scNodePtr* p_node); // 0x507ca0 (folded); PS2 tail-calls scListPtr::Remove(scNodePtr*), our RemoveNode
};

// SIZE 0x70
struct cCollisionInfo;
class scPartitionerMobile {
public:
	scPartitionerMobile(int p_capacity, scNodeBuffer* p_pool, scInfoList* p_list); // 0x507d10
	void Update();                                                          // 0x507d60
	int GetMobilesInArea(scPartitionerInfo* p_box, cAtomPhysics** p_buf); // 0x507e10
	int RayIntersect(scPartitionerInfo* p_box, const Vector& p_a, const Vector& p_b, cCollisionInfo& p_c); // segment query
	~scPartitionerMobile(); // PS2, unreferenced (no PC code)

	scXSpanList m_x;              // 0x00
	scZSpanList m_z;              // 0x14
	scList32 m_pairsX;       // 0x28
	scList32 m_pairsZ;       // 0x48
	scNodeBuffer* m_pool;       // 0x68
	scInfoList* m_list;  // 0x6c
};

int FUN_00507d90(cAtomPhysics* p_value, cAtomPhysics** p_begin, cAtomPhysics** p_end);
int FUN_00507dc0(
	cAtomPhysics** p_out,
	cAtomPhysics** p_begin,
	cAtomPhysics** p_end,
	cAtomPhysics** p_setBegin,
	cAtomPhysics** p_setEnd
);

#endif // SCLIST32_H
