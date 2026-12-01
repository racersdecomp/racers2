// frc1 FR-11 repro: which dead parameter slot a local's memory home takes depends on whether its live range
// overlaps the parameter's (a parameter dies at its last IL read). `(float) i` gives i a memory home (fild).
// Expected: a_* i defined before p_out's read -> i interferes with p_out; b_* after -> i may share p_out's slot.
struct V { float x, y, z; };
int F(int);

void a_before(int p_n, float p_t, V* p_out)
{
	int i = 0;
	int d = p_n - 1;
	p_out->x = 0.0f;
	for (; i <= d; i++) {
		p_out->y = (float) i * p_t + p_out->y;
		F(d - i);
	}
}

void b_after(int p_n, float p_t, V* p_out)
{
	p_out->x = 0.0f;
	int i = 0;
	int d = p_n - 1;
	for (; i <= d; i++) {
		p_out->y = (float) i * p_t + p_out->y;
		F(d - i);
	}
}

// c: same as a, but the count is read AFTER i is live too (i overlaps both p_n and p_out): i needs a local
void c_both(int p_n, float p_t, V* p_out)
{
	int i = 0;
	p_out->x = 0.0f;
	int d = p_n - 1;
	for (; i <= d; i++) {
		p_out->y = (float) i * p_t + p_out->y;
		F(d - i);
	}
}

// d: nothing overlaps: i defined after both parameter reads -> takes the FIRST free parameter slot (p_n)
void d_none(int p_n, float p_t, V* p_out)
{
	int d = p_n - 1;
	p_out->x = 0.0f;
	int i = 0;
	for (; i <= d; i++) {
		p_out->y = (float) i * p_t + p_out->y;
		F(d - i);
	}
}
