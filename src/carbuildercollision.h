#ifndef CARBUILDERCOLLISION_H
#define CARBUILDERCOLLISION_H

class cLegoUniqueBlocks;

// Size of a brick in collision cells. Only three bytes are used, but it is copied as a dword.
// SIZE 0x04
struct sBCDGridVector {
	sBCDGridVector()
	{
		m_x = 0;
		m_y = 0;
		m_z = 0;
	}
	// the car builder's static grid constants store these three bytes. PS2 sBCDGridVector: its ctor is absent from PS2 function list
	sBCDGridVector(unsigned char p_x, unsigned char p_y, unsigned char p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}

	unsigned char m_x; // 0x00
	unsigned char m_y; // 0x01
	unsigned char m_z; // 0x02
	unsigned char m_pad; // 0x03
};

// Header of a brick's collision file (<model>.BCD); the cells follow it.
// SIZE 0x0c
struct sBrickCollisionHeader {
	int m_unk0x00;     // 0x00
	sBCDGridVector m_origin; // 0x04 (carbuilder.cpp)
	sBCDGridVector m_size; // 0x08
};

// Collision data of every brick of a cLegoUniqueBlocks list, read from the bricks' .BCD files into one
// buffer ("Memory for storing car builder collision data"). The name is a guess.
// SIZE 0x100c
class cBrickCollisionData {
public:
	cBrickCollisionData(cLegoUniqueBlocks* p_bricks);
	~cBrickCollisionData();

	static void RotateGridCoords(sBCDGridVector* p_size, sBCDGridVector* p_out, const sBCDGridVector* p_in, int p_rot); // PS2 name
	void ReadBrickCollisionData();
	unsigned char* FindVoxelFlags(int p_brick, int p_rot, const sBCDGridVector* p_cell); // PS2 name: the flag byte GetVoxelFlags reads
	unsigned char GetVoxelFlags(int p_brick, int p_rot, const sBCDGridVector& p_cell);

	cLegoUniqueBlocks* m_bricks;                  // 0x00
	char* m_buffer;                           // 0x04
	int m_count;                              // 0x08
	sBrickCollisionHeader* m_headers[0x200];  // 0x0c
	unsigned char* m_cells[0x200];            // 0x80c
	void ReMinMax(sBCDGridVector& p_min, sBCDGridVector& p_max); // PS2, unreferenced (no PC code) (hdr29)
	void SaveBlockCollisionData(int p_brick); // PS2, unreferenced (no PC code) (hdr29)
	void GetGridPosFromModelPos(int p_brick, int p_rot, const Vector& p_pos, sBCDGridVector& p_cell); // PS2, unreferenced (no PC code) (hdr29)
	void ClearVoxelFlags(int p_brick, int p_rot, const sBCDGridVector& p_cell); // PS2, unreferenced (no PC code) (hdr29)
	void SetVoxelFlags(int p_brick, int p_rot, const sBCDGridVector& p_cell, unsigned char p_flags); // PS2, unreferenced (no PC code) (hdr29)
};

#endif // CARBUILDERCOLLISION_H
