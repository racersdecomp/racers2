void get(int *);
void use(int);
void getb(char *);

// arrays: same sizes, names permuted by @P@ (asm present)
void arrays_named()
{
	char @A@[4]; char @B@[8]; char @C@[12];
	getb(@A@); getb(@B@); getb(@C@);
	@ASM@
}

// ints with unequal reference counts: value 1 ref, height 4 refs (asm present)
void refs()
{
	int value; int height;
	get(&value); get(&height);
	use(height); use(height); use(height); use(value);
	@ASM@
}

// declaration order swapped against names6's order (asm present)
void names6r()
{
	int height; int width; int value; int index; int total; int count;
	get(&count); get(&total); get(&index); get(&value); get(&width); get(&height);
	use(count + total + index + value + width + height);
	@ASM@
}

// mixed: one int and one 8-byte array
void mixed()
{
	int value; char height[8];
	get(&value); getb(height);
	@ASM@
}
