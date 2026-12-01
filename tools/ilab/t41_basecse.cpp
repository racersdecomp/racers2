// csx2 lab: 0x448fc0 - is `car + 0x58` CSE'd across a call when the +0x58 part is a member object (car->m_body.F())
// vs a second base class (car->F()) vs a cast? Original: car in a stack slot, `lea ecx,[eax+0x58]` before the first
// call and `mov ecx,[slot]; add ecx,0x58` after it (no CSE temp).
// python tools/ilab/ilab.py tools/ilab/t41_basecse.cpp ; python tools/ilab/asmsum.py build/ilab/t41_basecse.asm b_
struct Vec { float x, y, z; };
struct Quat { float x, y, z, w; };
struct Obj { virtual void O00(); char m_pad[0x54]; };
struct Body {
	virtual void B00(); virtual void B04(); virtual void B08(); virtual void B0c(); virtual void B10();
	virtual Vec* B14(); virtual void B18(); virtual Quat* B1c();
};
struct CarM : Obj { Body m_body; };
struct CarB : Obj, Body { };
struct Ai { char m_pad[0x21c]; Vec m_pos; Quat m_rot; };
struct Sup { Ai* Get(Obj* p); };
struct Flags { char m_pad[0x38]; unsigned int m_bits; };
struct Me {
	char m_pad[0x88]; Sup* m_sup; char m_p2[0x120 - 0x8c]; Flags* m_flags; char m_p3[0x1e8 - 0x124]; Obj* m_car;
	void F1(); void F2(); void F3(); void F4(); void F5(); void F6(); void F7();
};
extern void Use(int b, Ai* a, Quat* q);

void Me::F1()  // member object, spelled through the member each time (ours now)
{
	unsigned int bits;
	if (m_flags != 0 && ((bits = m_flags->m_bits) & 1) != 0) {
		char c = bits;
		int bit2 = (c & 4) ? 1 : 0;
		Ai* ai = m_sup->Get(m_car);
		Quat* rot = ((CarM*) m_car)->m_body.B1c();
		Vec* pos = ((CarM*) m_car)->m_body.B14();
		ai->m_pos = *pos;
		ai->m_rot = *rot;
		Use(bit2, ai, rot);
	}
}
void Me::F2()  // member object through a named car
{
	unsigned int bits;
	if (m_flags != 0 && ((bits = m_flags->m_bits) & 1) != 0) {
		char c = bits;
		int bit2 = (c & 4) ? 1 : 0;
		Ai* ai = m_sup->Get(m_car);
		CarM* car = (CarM*) m_car;
		Quat* rot = car->m_body.B1c();
		Vec* pos = car->m_body.B14();
		ai->m_pos = *pos;
		ai->m_rot = *rot;
		Use(bit2, ai, rot);
	}
}
void Me::F3()  // second base through a named car
{
	unsigned int bits;
	if (m_flags != 0 && ((bits = m_flags->m_bits) & 1) != 0) {
		char c = bits;
		int bit2 = (c & 4) ? 1 : 0;
		Ai* ai = m_sup->Get(m_car);
		CarB* car = (CarB*) m_car;
		Quat* rot = car->B1c();
		Vec* pos = car->B14();
		ai->m_pos = *pos;
		ai->m_rot = *rot;
		Use(bit2, ai, rot);
	}
}
void Me::F4()  // second base, spelled through the member each time
{
	unsigned int bits;
	if (m_flags != 0 && ((bits = m_flags->m_bits) & 1) != 0) {
		char c = bits;
		int bit2 = (c & 4) ? 1 : 0;
		Ai* ai = m_sup->Get(m_car);
		Quat* rot = ((CarB*) m_car)->B1c();
		Vec* pos = ((CarB*) m_car)->B14();
		ai->m_pos = *pos;
		ai->m_rot = *rot;
		Use(bit2, ai, rot);
	}
}

inline void CopyState(Ai* p_ai, CarM* p_car)   // F5: both calls inside an inline, car an expression argument
{
	Quat* rot = p_car->m_body.B1c();
	Vec* pos = p_car->m_body.B14();
	p_ai->m_pos = *pos;
	p_ai->m_rot = *rot;
}
void Me::F5()
{
	unsigned int bits;
	if (m_flags != 0 && ((bits = m_flags->m_bits) & 1) != 0) {
		char c = bits;
		int bit2 = (c & 4) ? 1 : 0;
		Ai* ai = m_sup->Get(m_car);
		CopyState(ai, (CarM*) m_car);
		Use(bit2, ai, 0);
	}
}
inline Quat* GetRot(CarM* p_car) { return p_car->m_body.B1c(); }   // F6: one inline per call, same named car
inline Vec* GetPos(CarM* p_car) { return p_car->m_body.B14(); }
void Me::F6()
{
	unsigned int bits;
	if (m_flags != 0 && ((bits = m_flags->m_bits) & 1) != 0) {
		char c = bits;
		int bit2 = (c & 4) ? 1 : 0;
		Ai* ai = m_sup->Get(m_car);
		CarM* car = (CarM*) m_car;
		Quat* rot = GetRot(car);
		Vec* pos = GetPos(car);
		ai->m_pos = *pos;
		ai->m_rot = *rot;
		Use(bit2, ai, rot);
	}
}
void Me::F7()   // F7: named car, a join between the two calls
{
	unsigned int bits;
	if (m_flags != 0 && ((bits = m_flags->m_bits) & 1) != 0) {
		char c = bits;
		Ai* ai = m_sup->Get(m_car);
		CarM* car = (CarM*) m_car;
		Quat* rot = car->m_body.B1c();
		int bit2;
		if (c & 4) bit2 = 1; else bit2 = 0;
		Vec* pos = car->m_body.B14();
		ai->m_pos = *pos;
		ai->m_rot = *rot;
		Use(bit2, ai, rot);
	}
}
