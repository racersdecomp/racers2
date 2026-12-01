// csx2 lab: is c2's CSE of an adjusted `this` (this-0x58 in a second-base override) limited to an extended basic
// block (a chain of single-predecessor blocks)? 0x48c880: ours shares `lea edi,[esi-0x58]` from the push to the
// later virtual call; the original recomputes it. The compare `other == this` before a join is not shared in either.
// python tools/ilab/ilab.py tools/ilab/t40_ebbcse.cpp ; python tools/ilab/asmsum.py build/ilab/t40_ebbcse.asm e_
struct Msg { int x; };
extern Msg g_msg;
struct Obj {
	virtual void V00(); virtual void V04(); virtual void V08(); virtual void V0c(); virtual void V10();
	virtual void V14(); virtual void V18(); virtual void V1c(); virtual void V20(); virtual void V24();
	virtual void V28(); virtual void V2c(); virtual void V30(); virtual void V34(); virtual void V38();
	virtual void V3c(Msg* p_m, void* p_d);
	virtual void V40(); virtual void V44(); virtual void V48(); virtual void V4c(); virtual void V50();
	virtual void V54(); virtual void V58(); virtual void V5c(); virtual void V60();
	char m_pad[0x54];
};
struct Body {
	virtual void B00(); virtual void B04(); virtual void B08(); virtual void B0c(); virtual void B10();
	virtual void B14(); virtual void B18(); virtual void B1c(); virtual void B20(); virtual void B24();
	virtual void B28(); virtual void B2c(); virtual void B30(); virtual int B34();
	virtual void B38();
	virtual void B3c(int p_a, int p_b);
	Obj* m_owner;
};
struct Shape { int m_0; Obj* m_owner; };
struct Contact { char m_pad[0x28]; Shape* m_a; Shape* m_b; };
struct Trail { virtual void T00(); virtual void T04(); virtual void T08(); virtual void T0c(); virtual void T10();
	virtual void T14(); virtual void T18(); virtual void T1c(); virtual void T20(); virtual void T24();
	virtual void T28(); virtual void T2c(); virtual void T30(); virtual void T34(); };

// A: nested ifs (ours)
struct WA : Obj, Body { void B3c(int p_a, int p_b); char m_pad2[0x184 - 0x60 - 4]; int m_state; char m_p3[0x1d8 - 0x188]; int m_count; char m_p4[0x2cb0 - 0x1dc]; Trail* m_trail; };
void WA::B3c(int p_a, int p_b)
{
	Contact* c = (Contact*) p_a;
	if (m_state == 4) {
		Obj* other = c->m_a->m_owner;
		if (other == this) other = c->m_b->m_owner;
		other->V3c(&g_msg, this);
		if (m_state == 4) {
			if (++m_count == 0x32) V60(); else m_trail->T34();
		}
	}
}
// B: sequential ifs (a join before the second test)
struct WB : Obj, Body { void B3c(int p_a, int p_b); char m_pad2[0x184 - 0x60 - 4]; int m_state; char m_p3[0x1d8 - 0x188]; int m_count; char m_p4[0x2cb0 - 0x1dc]; Trail* m_trail; };
void WB::B3c(int p_a, int p_b)
{
	Contact* c = (Contact*) p_a;
	if (m_state == 4) {
		Obj* other = c->m_a->m_owner;
		if (other == this) other = c->m_b->m_owner;
		other->V3c(&g_msg, this);
	}
	if (m_state == 4) {
		if (++m_count == 0x32) V60(); else m_trail->T34();
	}
}
// C: early return, then the rest
struct WC : Obj, Body { void B3c(int p_a, int p_b); char m_pad2[0x184 - 0x60 - 4]; int m_state; char m_p3[0x1d8 - 0x188]; int m_count; char m_p4[0x2cb0 - 0x1dc]; Trail* m_trail; };
void WC::B3c(int p_a, int p_b)
{
	Contact* c = (Contact*) p_a;
	if (m_state != 4) return;
	Obj* other = c->m_a->m_owner;
	if (other == this) other = c->m_b->m_owner;
	other->V3c(&g_msg, this);
	if (m_state != 4) return;
	if (++m_count == 0x32) V60(); else m_trail->T34();
}
// D: other chosen by ternary (no join between compare and push), nested ifs
struct WD : Obj, Body { void B3c(int p_a, int p_b); char m_pad2[0x184 - 0x60 - 4]; int m_state; char m_p3[0x1d8 - 0x188]; int m_count; char m_p4[0x2cb0 - 0x1dc]; Trail* m_trail; };
void WD::B3c(int p_a, int p_b)
{
	Contact* c = (Contact*) p_a;
	if (m_state == 4) {
		Obj* other = c->m_a->m_owner;
		if (other == this) other = c->m_b->m_owner;
		other->V3c(&g_msg, this);
		if (m_state == 4) {
			m_count++;
			if (m_count == 0x32) V60(); else m_trail->T34();
		}
	}
}
