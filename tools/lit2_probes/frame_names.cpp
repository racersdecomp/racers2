void get(int *);
void use(int);
void getb(char *);

// two address-taken ints, same counts, same reference order; names come from @N1@ / @N2@
void names2() { int @N1@; int @N2@; get(&@N1@); get(&@N2@); use(@N1@ + @N2@); @ASM@ }

// six address-taken ints; names are fixed so the template varies only the asm switch
void names6()
{
	int count; int total; int index; int value; int width; int height;
	get(&count); get(&total); get(&index); get(&value); get(&width); get(&height);
	use(count + total + index + value + width + height);
	@ASM@
}

// arrays of different sizes (FR10: any __asm reverses the order)
void arrays()
{
	char a4[4]; char a8[8]; char a12[12]; char a16[16]; char a20[20];
	getb(a4); getb(a8); getb(a12); getb(a16); getb(a20);
	@ASM@
}
