// One compilation unit (0x507790 - 0x508490): the collision broad phase. It opens with the
// compiler-generated dynamic initialiser of maths.h's DOUBLE_PI (0x507790 jmp -> 0x5077a0, this
// unit's copy at 0x6fd5b8, pi at 0x537530), so the unit includes maths.h first.
#include "speedconv.h"
#include "maths.h"
#include "sclist32.h"
#include "camerarig.h"

#include "collisiongrid.h"
#include "collisionworld.h"
#include "memmanager.h"

// Which entry types may collide, indexed by m_type + 4 (types outside -4..1 are clamped).
// GLOBAL: LEGORACERS2 0x53753c
const int g_collisionTable[6][6] = {
	{0, 0, 1, 0, 1, 0},
	{0, 0, 0, 1, 0, 1},
	{1, 0, 0, 1, 0, 1},
	{0, 1, 1, 0, 0, 1},
	{1, 0, 0, 0, 0, 1},
	{0, 1, 1, 1, 1, 1},
};

inline int FUN_inline_CanCollide(int a, int b)
{
	if (a == b) {
		return 0;
	}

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

	return g_collisionTable[a + 4][b + 4];
}

// PS2: scPartitionerInfo::CanCollide(scPartitionerInfo*) const (scPartitionerMobile.cpp). The type test reads the
// two members directly; the clamps work on copies (rrs1: compare-on-params costs one extra rr scratch step).
inline int FUN_inline_CanCollideInfo(const scPartitionerInfo* p_this, const scPartitionerInfo* p_other)
{
	if (p_this->m_type == p_other->m_type) {
		return 0;
	}

	int a = p_this->m_type;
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

	return g_collisionTable[a + 4][b + 4];
}

#define ENTRY(p_node) ((scPartitionerInfo*) (p_node)->m_data)
inline void FUN_inline_XorSwap(int& p_a, int& p_b)
{
	p_a ^= p_b;
	p_b ^= p_a;
	p_a ^= p_b;
}

// FUNCTION: LEGORACERS2 0x5077b0
sIdPair::sIdPair()
{
	m_hi = 0;
	m_lo = 0;
}

// sIdPair::SetKey (writes the key dword) is identical to cScriptActor::SetSkeleton (0x47c260; m_owner at +0): the
// original linker folded the two, so the original calls that function. Called as it, on the pair.
static inline void IdPairSetKey(sIdPair* p_pair, int p_key)
{
	((cScriptActor*) p_pair)->SetSkeleton((sCamOwner*) p_key);
}

// FUNCTION: LEGORACERS2 0x5077c0
sIdPair::sIdPair(int p_key)
{
	IdPairSetKey(this, p_key);
}

// Not annotated and no longer called: the body the original linker folded into 0x47c260 (kept only so the symbol
// population, which the compiler's numbering ties depend on, stays as it was).
void sIdPair::SetKey(int p_key)
{
	*(int*) this = p_key;
}

// FUNCTION: LEGORACERS2 0x5077e0
sIdPair::sIdPair(int p_first, int p_second)
{
	if (p_second < p_first) {
		p_first ^= p_second;
		p_second ^= p_first;
		p_first ^= p_second;
	}

	m_hi = p_second;
	m_lo = p_first;
}

// FUNCTION: LEGORACERS2 0x507800
int sIdPair::operator<(const sIdPair& p_other)
{
	return GetKey() < ((sIdPair&) p_other).GetKey();
}

// FUNCTION: LEGORACERS2 0x507830
int sIdPair::operator>=(const sIdPair& p_other)
{
	return GetKey() >= ((sIdPair&) p_other).GetKey();
}

// FUNCTION: LEGORACERS2 0x507860
int sIdPair::operator==(const sIdPair& p_other)
{
	return GetKey() == ((sIdPair&) p_other).GetKey();
}

// FUNCTION: LEGORACERS2 0x507890
int sIdPair::GetLo()
{
	return m_lo;
}

// FUNCTION: LEGORACERS2 0x5078a0
int sIdPair::GetHi()
{
	return m_hi;
}

// FUNCTION: LEGORACERS2 0x5078b0 FOLDED
int sIdPair::GetKey()
{
	return *(int*) this;
}


// FUNCTION: LEGORACERS2 0x5078c0
scList32::scList32(int p_capacity, scInfoList* p_owner)
{
	m_capacity = p_capacity;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_entries = (sScEntry*) mm->GetMemory(m_capacity * sizeof(sScEntry), "New scList32.");
	m_head.m_next = 0xffff;
	m_end = &m_entries[0xffff];
	m_unique = 0;
	m_count = 0;
	m_owner = p_owner;
}

// FUNCTION: LEGORACERS2 0x507910
int scList32::Add(int p_a, int p_b)
{
	if (!FUN_00507a00(p_a, p_b)) {
		return 1;
	}

	sIdPair pair(p_a, p_b);
	return FUN_inline_Insert(pair.GetKey());
}

// FUNCTION: LEGORACERS2 0x507a00
int scList32::FUN_00507a00(int p_indexA, int p_indexB)
{
	scPartitionerInfo* entryB = GetEntry(p_indexB);
	int typeA = GetEntry(p_indexA)->m_type;
	return FUN_inline_CanCollide(typeA, entryB->m_type);
}

// FUNCTION: LEGORACERS2 0x507a80
void scList32::FUN_00507a80(scList32* p_other)
{
	if (!m_count || !p_other->m_count) {
		return;
	}

	// match-only: the first entry is computed twice (one value for the empty test, kept in a register across
	// the pair constructors, and the loop cursor in its own stack slot); one variable gets the register.
	sScEntry* first = &m_entries[m_head.m_next];
	sScEntry* entry = &m_entries[m_head.m_next];
	sScEntry* other = &p_other->m_entries[p_other->m_head.m_next];
	sIdPair pair;
	sIdPair otherPair(other->m_value);

	if (first == m_end) {
		return;
	}

	do {
		IdPairSetKey(&pair, entry->m_value);

		if (pair >= otherPair) {
			if (!(pair == otherPair)) {
				while (otherPair < pair) {
					other = &p_other->m_entries[other->m_next];
					if (other == p_other->m_end) {
						return;
					}

					IdPairSetKey(&otherPair, other->m_value);
				}

				if (!(pair == otherPair)) {
					goto next;
				}
			}

			{
				int lo = pair.GetLo();
				cCollisionObject* bodyA = GetBody(lo);
				cCollisionObject* bodyB = GetBody(pair.GetHi());
				pCollisionManager->Intersect(bodyA, bodyB);
			}
		}

	next:
		entry = &m_entries[entry->m_next];
	} while (entry != m_end);
}

// FUNCTION: LEGORACERS2 0x507bc0
cCollisionObject* scList32::GetBody(int p_index)
{
	return m_owner->FUN_004f51a0(p_index);
}

// FUNCTION: LEGORACERS2 0x507bd0
scPartitionerInfo* scList32::GetEntry(int p_index)
{
	return m_owner->BuildObjectList(p_index);
}

// FUNCTION: LEGORACERS2 0x507be0
scXSpanList::scXSpanList(scInfoList* p_owner, scNodeBuffer* p_pool) : cAxisList(p_pool)
{
	m_owner = p_owner;
}

// FUNCTION: LEGORACERS2 0x507c10
float scXSpanList::GetMin(scNodePtr* p_node)
{
	return ENTRY(p_node)->m_minX;
}

// FUNCTION: LEGORACERS2 0x507c20
int cAxisList::FUN_00507c20(scNodePtr* p_a, scNodePtr* p_b)
{
	return FUN_inline_CanCollideInfo(ENTRY(p_a), ENTRY(p_b));
}

// FUNCTION: LEGORACERS2 0x507c90
float scXSpanList::GetMax(scNodePtr* p_node)
{
	return ENTRY(p_node)->m_maxX;
}

// FUNCTION: LEGORACERS2 0x507ca0
int cAxisList::RemoveEntry(scNodePtr* p_node)
{
	return RemoveNode(p_node);
}

// FUNCTION: LEGORACERS2 0x507cb0
scZSpanList::scZSpanList(scInfoList* p_owner, scNodeBuffer* p_pool) : cAxisList(p_pool)
{
	m_owner = p_owner;
}

// FUNCTION: LEGORACERS2 0x507ce0
float scZSpanList::GetMin(scNodePtr* p_node)
{
	return ENTRY(p_node)->m_minZ;
}

// FUNCTION: LEGORACERS2 0x507cf0
float scZSpanList::GetMax(scNodePtr* p_node)
{
	return ENTRY(p_node)->m_maxZ;
}

// FUNCTION: LEGORACERS2 0x507d00
int cAxisList::GetIndex(scNodePtr* p_node)
{
	return ENTRY(p_node)->m_index;
}

// FUNCTION: LEGORACERS2 0x507d10
scPartitionerMobile::scPartitionerMobile(int p_capacity, scNodeBuffer* p_pool, scInfoList* p_list)
	: m_x(p_list, p_pool), m_z(p_list, p_pool), m_pairsX(p_capacity, p_list), m_pairsZ(p_capacity, p_list)
{
	m_list = p_list;
	m_pool = p_pool;
}

// FUNCTION: LEGORACERS2 0x507d60
void scPartitionerMobile::Update()
{
	m_x.FUN_00507ef0(&m_pairsX);
	m_z.FUN_00507f80(&m_pairsZ);
	m_pairsX.FUN_00507a80(&m_pairsZ);
}

// FUNCTION: LEGORACERS2 0x507d90
int FUN_00507d90(sCollisionShape* p_value, sCollisionShape** p_begin, sCollisionShape** p_end)
{
	for (; p_begin != p_end; p_begin++) {
		if (*p_begin == p_value) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x507dc0
int FUN_00507dc0(
	sCollisionShape** p_out,
	sCollisionShape** p_begin,
	sCollisionShape** p_end,
	sCollisionShape** p_setBegin,
	sCollisionShape** p_setEnd
)
{
	sCollisionShape** out = p_out;

	for (; p_begin != p_end; p_begin++) {
		if (FUN_00507d90(*p_begin, p_setBegin, p_setEnd)) {
			*out++ = *p_begin;
		}
	}

	return out - p_out;
}

// FUNCTION: LEGORACERS2 0x507e10
int scPartitionerMobile::Query(scPartitionerInfo* p_box, sCollisionShape** p_buf)
{
	int max = (int) *p_buf;
	int countX = m_x.Query(p_box, p_buf, max);
	sCollisionShape** rest = p_buf + countX;
	int countZ = m_z.Query(p_box, rest, max - countX);
	return FUN_00507dc0(p_buf, p_buf, rest, rest, rest + countZ);
}

// FUNCTION: LEGORACERS2 0x507e60
int scPartitionerMobile::RayIntersect(scPartitionerInfo* p_box, void* p_start, void* p_end, void* p_hit)
{
	int result;
	int count;
	sCollisionShape* shapes[0x100];

	shapes[0] = (sCollisionShape*) 0x100;
	count = Query(p_box, shapes);
	result = 0;

	if (count > 0) {
		for (int i = 0; i < count; i++) {
			if (shapes[i]->m_unk0x08->RayIntersect((const Vector*) p_start, (const Vector*) p_end, (sUnk0x4d81b0*) p_hit)) {
				result = 1;
			}
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x507ef0
void scXSpanList::FUN_00507ef0(scList32* p_pairs)
{
	p_pairs->Clear();

	for (scNodePtr* node = m_head; node; node = node->m_next) {
		float max = GetMax(node);

		for (scNodePtr* other = node->m_next; other && GetMin(other) <= max; other = other->m_next) {
			if (FUN_00507c20(node, other)) {
				if (!p_pairs->Add(GetIndex(node), GetIndex(other))) {
					return;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x507f80
void scZSpanList::FUN_00507f80(scList32* p_pairs)
{
	p_pairs->Clear();

	for (scNodePtr* node = m_head; node; node = node->m_next) {
		float max = GetMax(node);

		for (scNodePtr* other = node->m_next; other && GetMin(other) <= max; other = other->m_next) {
			if (FUN_00507c20(node, other)) {
				if (!p_pairs->Add(GetIndex(node), GetIndex(other))) {
					return;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x508010
void scXSpanList::Update(scNodePtr* p_node)
{
	scNodePtr* next = p_node->m_next;
	if (next && ENTRY(p_node)->m_minX > ENTRY(next)->m_minX) {
		do {
			FUN_inline_XorSwap(p_node->m_data, next->m_data);
			FUN_inline_XorSwap((int&) ENTRY(p_node)->m_nodeX, (int&) ENTRY(next)->m_nodeX);
			p_node = next;
			next = next->m_next;
		} while (next && ENTRY(p_node)->m_minX > ENTRY(next)->m_minX);
		return;
	}

	scNodePtr* prev = p_node->m_prev;
	if (prev && ENTRY(prev)->m_minX > ENTRY(p_node)->m_minX) {
		do {
			FUN_inline_XorSwap(prev->m_data, p_node->m_data);
			FUN_inline_XorSwap((int&) ENTRY(prev)->m_nodeX, (int&) ENTRY(p_node)->m_nodeX);
			p_node = prev;
			prev = prev->m_prev;
			if (!prev) {
				return;
			}
		} while (ENTRY(prev)->m_minX > ENTRY(p_node)->m_minX);
	}
}

// FUNCTION: LEGORACERS2 0x508100
void scZSpanList::Update(scNodePtr* p_node)
{
	scNodePtr* next = p_node->m_next;
	if (next && ENTRY(p_node)->m_minZ > ENTRY(next)->m_minZ) {
		do {
			FUN_inline_XorSwap(p_node->m_data, next->m_data);
			FUN_inline_XorSwap((int&) ENTRY(p_node)->m_nodeZ, (int&) ENTRY(next)->m_nodeZ);
			p_node = next;
			next = next->m_next;
		} while (next && ENTRY(p_node)->m_minZ > ENTRY(next)->m_minZ);
		return;
	}

	scNodePtr* prev = p_node->m_prev;
	if (prev && ENTRY(prev)->m_minZ > ENTRY(p_node)->m_minZ) {
		do {
			FUN_inline_XorSwap(prev->m_data, p_node->m_data);
			FUN_inline_XorSwap((int&) ENTRY(prev)->m_nodeZ, (int&) ENTRY(p_node)->m_nodeZ);
			p_node = prev;
			prev = prev->m_prev;
			if (!prev) {
				return;
			}
		} while (ENTRY(prev)->m_minZ > ENTRY(p_node)->m_minZ);
	}
}

// FUNCTION: LEGORACERS2 0x5081f0
int scZSpanList::Query(scPartitionerInfo* p_box, sCollisionShape** p_out, int p_max)
{
	sCollisionShape** out = p_out;
	sCollisionShape** end = p_out + p_max;

	for (scNodePtr* node = m_head; node; node = node->m_next) {
		float min = GetMin(node);
		float max = GetMax(node);

		if (p_box->m_maxZ < min) {
			break;
		}

		if (p_box->m_minZ <= max) {
			if (out == end) {
				break;
			}

			*out++ = m_owner->FUN_004f51a0(GetIndex(node))->FUN_inline_GetShape();
		}
	}

	return out - p_out;
}

// FUNCTION: LEGORACERS2 0x508290
int scXSpanList::Query(scPartitionerInfo* p_box, sCollisionShape** p_out, int p_max)
{
	sCollisionShape** out = p_out;
	sCollisionShape** end = p_out + p_max;

	for (scNodePtr* node = m_head; node; node = node->m_next) {
		float min = GetMin(node);
		float max = GetMax(node);

		if (p_box->m_maxX < min) {
			break;
		}

		if (p_box->m_minX <= max) {
			if (out == end) {
				break;
			}

			*out++ = m_owner->FUN_004f51a0(GetIndex(node))->FUN_inline_GetShape();
		}
	}

	return out - p_out;
}

// FUNCTION: LEGORACERS2 0x508330
scNodePtr* scXSpanList::Add(scPartitionerInfo* p_entry)
{
	scNodePtr* node;
	if (!m_head) {
		node = m_head = p_entry->m_nodeX = m_pool->New((int) p_entry, m_head);
	} else {
		m_head = m_pool->New((int) p_entry, m_head);
		p_entry->m_nodeX = m_head;

		node = m_head;
		scNodePtr* next = node->m_next;
		if (ENTRY(next)->m_minX <= ENTRY(node)->m_minX) {
			do {
				FUN_inline_XorSwap(next->m_data, node->m_data);
				FUN_inline_XorSwap((int&) ENTRY(next)->m_nodeX, (int&) ENTRY(node)->m_nodeX);
				if (!next->m_next) {
					break;
				}

				node = next;
				next = next->m_next;
			} while (ENTRY(node)->m_minX > ENTRY(next)->m_minX);
		}
	}

	return node;
}

// FUNCTION: LEGORACERS2 0x5083e0
scNodePtr* scZSpanList::Add(scPartitionerInfo* p_entry)
{
	scNodePtr* node;
	if (!m_head) {
		node = m_head = p_entry->m_nodeZ = m_pool->New((int) p_entry, m_head);
	} else {
		m_head = m_pool->New((int) p_entry, m_head);
		p_entry->m_nodeZ = m_head;

		node = m_head;
		scNodePtr* next = node->m_next;
		if (ENTRY(next)->m_minZ <= ENTRY(node)->m_minZ) {
			do {
				FUN_inline_XorSwap(next->m_data, node->m_data);
				FUN_inline_XorSwap((int&) ENTRY(next)->m_nodeZ, (int&) ENTRY(node)->m_nodeZ);
				if (!next->m_next) {
					break;
				}

				node = next;
				next = next->m_next;
			} while (ENTRY(node)->m_minZ > ENTRY(next)->m_minZ);
		}
	}

	return node;
}
