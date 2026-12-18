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

#define ENTRY(p_node) ((scPartitionerInfo*) (p_node)->m_data)
inline void XorSwap(int& p_a, int& p_b)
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
	((cScriptActor*) p_pair)->SetSkeleton((cSkeleton*) p_key);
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
	m_key = p_key;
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
	return GetKey() < p_other.GetKey();
}

// FUNCTION: LEGORACERS2 0x507830
int sIdPair::operator>=(const sIdPair& p_other)
{
	return GetKey() >= p_other.GetKey();
}

// FUNCTION: LEGORACERS2 0x507860
int sIdPair::operator==(const sIdPair& p_other)
{
	return GetKey() == p_other.GetKey();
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
int sIdPair::GetKey() const
{
	return m_key;
}


// FUNCTION: LEGORACERS2 0x5078c0
scTestList::scTestList(int p_capacity, scInfoList* p_owner)
{
	m_capacity = p_capacity;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_entries = (sScEntry*) mm->GetMemory(m_capacity * sizeof(sScEntry), "New scTestList.");
	m_head.m_next = 0xffff;
	m_end = &m_entries[0xffff];
	m_unique = 0;
	m_count = 0;
	m_owner = p_owner;
}

// FUNCTION: LEGORACERS2 0x507910
int scTestList::Add(int p_a, int p_b)
{
	if (!CanCollide(p_a, p_b)) {
		return 1;
	}

	sIdPair pair(p_a, p_b);
	return FUN_inline_Insert(pair.GetKey());
}

// FUNCTION: LEGORACERS2 0x507a00
int scTestList::CanCollide(int p_indexA, int p_indexB)
{
	scPartitionerInfo* entryB = GetEntry(p_indexB);
	return GetEntry(p_indexA)->CanCollide(entryB);
}

// FUNCTION: LEGORACERS2 0x507a80
void scTestList::Intersect(const scTestList& p_other) const
{
	if (!m_count || !p_other.m_count) {
		return;
	}

	sScEntry* entry = &m_entries[m_head.m_next];
	sScEntry* other = &p_other.m_entries[p_other.m_head.m_next];
	sIdPair pair;
	sIdPair otherPair(other->m_value);

	while (entry != m_end) {
		IdPairSetKey(&pair, entry->m_value);

		if (pair >= otherPair) {
			if (pair == otherPair) {
				cCollisionObject* bodyA = GetBody(pair.GetLo());
				cCollisionObject* bodyB = GetBody(pair.GetHi());
				pCollisionManager->Intersect(bodyA, bodyB);
			}
			else {
				while (otherPair < pair) {
					other = &p_other.m_entries[other->m_next];
					if (other == p_other.m_end) {
						return;
					}

					IdPairSetKey(&otherPair, other->m_value);
				}

				if (pair == otherPair) {
					cCollisionObject* bodyA = GetBody(pair.GetLo());
					cCollisionObject* bodyB = GetBody(pair.GetHi());
					pCollisionManager->Intersect(bodyA, bodyB);
				}
			}
		}

		entry = &m_entries[entry->m_next];
	}
}

// FUNCTION: LEGORACERS2 0x507bc0
cCollisionObject* scTestList::GetBody(int p_index) const
{
	return m_owner->GetCollisionObject(p_index);
}

// FUNCTION: LEGORACERS2 0x507bd0
scPartitionerInfo* scTestList::GetEntry(int p_index)
{
	return m_owner->GetInfo(p_index);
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
int cAxisList::CanCollide(scNodePtr* p_a, scNodePtr* p_b)
{
	return ENTRY(p_a)->CanCollide(ENTRY(p_b));
}

// FUNCTION: LEGORACERS2 0x507c90
float scXSpanList::GetMax(scNodePtr* p_node)
{
	return ENTRY(p_node)->m_maxX;
}

// FUNCTION: LEGORACERS2 0x507ca0 FOLDED
int scXSpanList::Remove(scNodePtr* p_node)
{
	return RemoveNode(p_node);
}

// FUNCTION: LEGORACERS2 0x507ca0 FOLDED
int scZSpanList::Remove(scNodePtr* p_node)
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
	m_x.Intersect(&m_pairsX);
	m_z.Intersect(&m_pairsZ);
	m_pairsX.Intersect(m_pairsZ);
}

// FUNCTION: LEGORACERS2 0x507d90
int ContainsValue(cAtomPhysics* p_value, cAtomPhysics** p_begin, cAtomPhysics** p_end)
{
	for (; p_begin != p_end; p_begin++) {
		if (*p_begin == p_value) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x507dc0
int MergeMatchingValues(
	cAtomPhysics** p_out,
	cAtomPhysics** p_begin,
	cAtomPhysics** p_end,
	cAtomPhysics** p_setBegin,
	cAtomPhysics** p_setEnd
)
{
	cAtomPhysics** out = p_out;

	for (; p_begin != p_end; p_begin++) {
		if (ContainsValue(*p_begin, p_setBegin, p_setEnd)) {
			*out++ = *p_begin;
		}
	}

	return out - p_out;
}

// FUNCTION: LEGORACERS2 0x507e10
int scPartitionerMobile::GetMobilesInArea(scPartitionerInfo* p_box, cAtomPhysics** p_buf)
{
	int max = (int) *p_buf;
	int countX = m_x.Query(p_box, p_buf, max);
	cAtomPhysics** rest = p_buf + countX;
	int countZ = m_z.Query(p_box, rest, max - countX);
	return MergeMatchingValues(p_buf, p_buf, rest, rest, rest + countZ);
}

// FUNCTION: LEGORACERS2 0x507e60
int scPartitionerMobile::RayIntersect(scPartitionerInfo* p_box, const Vector& p_start, const Vector& p_end, cCollisionInfo& p_hit)
{
	int result;
	int count;
	cAtomPhysics* shapes[0x100];

	shapes[0] = (cAtomPhysics*) 0x100;
	count = GetMobilesInArea(p_box, shapes);
	result = 0;

	if (count > 0) {
		for (int i = 0; i < count; i++) {
			if (shapes[i]->m_pCollObject->RayIntersect(p_start, p_end, p_hit)) {
				result = 1;
			}
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x507ef0
void scXSpanList::Intersect(scTestList* p_pairs)
{
	p_pairs->Clear();

	for (scNodePtr* node = m_head; node; node = node->m_next) {
		float max = GetMax(node);

		for (scNodePtr* other = node->m_next; other && GetMin(other) <= max; other = other->m_next) {
			if (CanCollide(node, other)) {
				if (!p_pairs->Add(GetIndex(node), GetIndex(other))) {
					return;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x507f80
void scZSpanList::Intersect(scTestList* p_pairs)
{
	p_pairs->Clear();

	for (scNodePtr* node = m_head; node; node = node->m_next) {
		float max = GetMax(node);

		for (scNodePtr* other = node->m_next; other && GetMin(other) <= max; other = other->m_next) {
			if (CanCollide(node, other)) {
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
			XorSwap(p_node->m_data, next->m_data);
			XorSwap((int&) ENTRY(p_node)->m_nodeX, (int&) ENTRY(next)->m_nodeX);
			p_node = next;
			next = next->m_next;
		} while (next && ENTRY(p_node)->m_minX > ENTRY(next)->m_minX);
		return;
	}

	scNodePtr* prev = p_node->m_prev;
	if (prev && ENTRY(prev)->m_minX > ENTRY(p_node)->m_minX) {
		do {
			XorSwap(prev->m_data, p_node->m_data);
			XorSwap((int&) ENTRY(prev)->m_nodeX, (int&) ENTRY(p_node)->m_nodeX);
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
			XorSwap(p_node->m_data, next->m_data);
			XorSwap((int&) ENTRY(p_node)->m_nodeZ, (int&) ENTRY(next)->m_nodeZ);
			p_node = next;
			next = next->m_next;
		} while (next && ENTRY(p_node)->m_minZ > ENTRY(next)->m_minZ);
		return;
	}

	scNodePtr* prev = p_node->m_prev;
	if (prev && ENTRY(prev)->m_minZ > ENTRY(p_node)->m_minZ) {
		do {
			XorSwap(prev->m_data, p_node->m_data);
			XorSwap((int&) ENTRY(prev)->m_nodeZ, (int&) ENTRY(p_node)->m_nodeZ);
			p_node = prev;
			prev = prev->m_prev;
			if (!prev) {
				return;
			}
		} while (ENTRY(prev)->m_minZ > ENTRY(p_node)->m_minZ);
	}
}

// FUNCTION: LEGORACERS2 0x5081f0
int scZSpanList::Query(scPartitionerInfo* p_box, cAtomPhysics** p_out, int p_max)
{
	cAtomPhysics** out = p_out;
	cAtomPhysics** end = p_out + p_max;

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

			*out++ = m_owner->GetCollisionObject(GetIndex(node))->m_owner;
		}
	}

	return out - p_out;
}

// FUNCTION: LEGORACERS2 0x508290
int scXSpanList::Query(scPartitionerInfo* p_box, cAtomPhysics** p_out, int p_max)
{
	cAtomPhysics** out = p_out;
	cAtomPhysics** end = p_out + p_max;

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

			*out++ = m_owner->GetCollisionObject(GetIndex(node))->m_owner;
		}
	}

	return out - p_out;
}

// FUNCTION: LEGORACERS2 0x508330
scNodePtr* scXSpanList::Add(scPartitionerInfo* p_entry)
{
	scNodePtr* node;
	if (!m_head) {
		node = m_head = p_entry->m_nodeX = m_pool->New(p_entry, m_head);
	} else {
		m_head = m_pool->New(p_entry, m_head);
		p_entry->m_nodeX = m_head;

		node = m_head;
		scNodePtr* next = node->m_next;
		if (ENTRY(next)->m_minX <= ENTRY(node)->m_minX) {
			do {
				XorSwap(next->m_data, node->m_data);
				XorSwap((int&) ENTRY(next)->m_nodeX, (int&) ENTRY(node)->m_nodeX);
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
		node = m_head = p_entry->m_nodeZ = m_pool->New(p_entry, m_head);
	} else {
		m_head = m_pool->New(p_entry, m_head);
		p_entry->m_nodeZ = m_head;

		node = m_head;
		scNodePtr* next = node->m_next;
		if (ENTRY(next)->m_minZ <= ENTRY(node)->m_minZ) {
			do {
				XorSwap(next->m_data, node->m_data);
				XorSwap((int&) ENTRY(next)->m_nodeZ, (int&) ENTRY(node)->m_nodeZ);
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
