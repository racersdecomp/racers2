// rpw1 lab: what counts in a block's priority weight N_b (python tools/regprio.py <this> --fn NAME --nb --quiet)
struct V {
	float x, y, z;
	float nx, ny, nz;
};

extern int g_tab[];
int Get(int, int);

// base: tail block holds z, p_z1, v, const 24, f, const 4
int nb_base(V* v, int* f, int p_z0, int p_z1, int a, int b)
{
	float m = 0.0f;
	int z;

	for (z = p_z0; z <= p_z1; z++) {
		if (a == 0) {
			a = Get(z, b);
		}

		*f = a & 1;
		v->x = (float) z;

		if (v->x > m) {
			m = v->x;
		}

		v++;
		f++;
	}

	return m > 1.0f ? a : b;
}

// TM1: f++ in both arms: f and const 4 leave the tail block
int nb_tm1(V* v, int* f, int p_z0, int p_z1, int a, int b)
{
	float m = 0.0f;
	int z;

	for (z = p_z0; z <= p_z1; z++) {
		if (a == 0) {
			a = Get(z, b);
		}

		*f = a & 1;
		v->x = (float) z;

		if (v->x > m) {
			m = v->x;
			f++;
		}
		else {
			f++;
		}

		v++;
	}

	return m > 1.0f ? a : b;
}

// single-use temporary against a value used in two blocks (cross-block range)
int nb_cse(V* v, int* f, int p_z0, int p_z1, int a, int b)
{
	float m = 0.0f;
	int z;

	for (z = p_z0; z <= p_z1; z++) {
		if (z < f[3] || z >= f[3] + b) {
			a = Get(z, b);
		}

		*f = a & 1;
		v->x = (float) z;

		if (v->x > m) {
			m = v->x;
		}

		v++;
		f++;
	}

	return m > 1.0f ? a : b;
}
