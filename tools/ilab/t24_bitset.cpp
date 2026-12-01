// mcn1 ilab repro: which spellings of a constant bitfield store keep a VALUE RANGE (load / and / store through a
// register: `mov eax,[edx+0x64]; and al,0xfe; mov [edx+0x64],eax`) instead of the RMW `and dword [m],~1`.
// The value range takes eax, so the pointer range moves to the next register (0x4d7300 / 0x4d65a0: edx).
// Run: python tools/ilab/ilab.py tools/ilab/t24_bitset.cpp ; python tools/ilab/asmsum.py build/ilab/t24_bitset.asm s_
// Result (2026-12-01, VC6 SP5 /O2): see notes/workers/mcn1.md "ilab t24".
struct sFlags {
	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
};
struct sBody {
	int m_pad[3];
	sFlags m_bits;          // 0x0c
};
struct sObj {
	char m_pad[0x58];
	sBody m_body;           // 0x58
};
struct sOwner {
	char m_pad[0x8c];
	sObj* m_target;         // 0x8c
	int m_pad2[3];
	unsigned int m_flags;   // 0x9c
};

inline void SetPlain(sBody* p_body, int p_on) { p_body->m_bits.m_bit0 = p_on; }
inline void SetNe(sBody* p_body, int p_on) { p_body->m_bits.m_bit0 = p_on != 0; }
inline void SetTern(sBody* p_body, int p_on) { p_body->m_bits.m_bit0 = p_on ? 1 : 0; }
inline void SetBool(sBody* p_body, bool p_on) { p_body->m_bits.m_bit0 = p_on; }
inline void SetNot(sBody* p_body, int p_off) { p_body->m_bits.m_bit0 = !p_off; }

void c_base(sOwner* o)
{
	sObj* t = o->m_target;
	if (t) {
		t->m_body.m_bits.m_bit0 = 0;
	}
	o->m_flags |= 0x80;
}

void s_plain(sOwner* o)
{
	sObj* t = o->m_target;
	if (t) {
		SetPlain(&t->m_body, 0);
	}
	o->m_flags |= 0x80;
}

void s_ne(sOwner* o)
{
	sObj* t = o->m_target;
	if (t) {
		SetNe(&t->m_body, 0);
	}
	o->m_flags |= 0x80;
}

void s_tern(sOwner* o)
{
	sObj* t = o->m_target;
	if (t) {
		SetTern(&t->m_body, 0);
	}
	o->m_flags |= 0x80;
}

void s_bool(sOwner* o)
{
	sObj* t = o->m_target;
	if (t) {
		SetBool(&t->m_body, false);
	}
	o->m_flags |= 0x80;
}

void s_not(sOwner* o)
{
	sObj* t = o->m_target;
	if (t) {
		SetNot(&t->m_body, 1);
	}
	o->m_flags |= 0x80;
}

void s_inline_ne(sOwner* o)
{
	sObj* t = o->m_target;
	if (t) {
		int on = 0;
		t->m_body.m_bits.m_bit0 = on != 0;
	}
	o->m_flags |= 0x80;
}

void s_set1_ne(sOwner* o)
{
	sObj* t = o->m_target;
	if (t) {
		SetNe(&t->m_body, 1);
	}
	o->m_flags |= 0x80;
}
