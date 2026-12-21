#ifndef RGBA_H
#define RGBA_H

// A colour in memory order red, green, blue, alpha (PS2 cRGBA, size 4): the argument of vizSetColour
// (0x4e8b40, PS2 vizSetColour(const cRGBA&)) and vzVertexPack::Build (0x5028f0, PS2 Build(int, cRGBA, ...)).
// SIZE 0x4
class cRGBA {
public:
	cRGBA() {}
	// Inlined everywhere except inside the surface record's ctor in cLegoWheel::UpdatePhysics, where the nested
	// budget is below its size (whl1): its one out-of-line copy follows 0x44b3d0.
	// FUNCTION: LEGORACERS2 0x44bda0
	cRGBA(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
		: Red(p_r), Green(p_g), Blue(p_b), Alpha(p_a)
	{
	}

	unsigned char Red; // 0x00 Red
	unsigned char Green; // 0x01 Green
	unsigned char Blue; // 0x02 Blue
	unsigned char Alpha; // 0x03 Alpha
};

#endif // RGBA_H
