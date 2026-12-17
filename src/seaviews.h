#ifndef SEAVIEWS_H
#define SEAVIEWS_H

// Views of the renderer objects the sea uses, only reached through their vtables (unnamed slots
// are not used by the sea). Index buffer (the vertex buffer is cVertexBuffer).

class cSeaIndexBuffer {
public:
	virtual void Delete() = 0;
	virtual int Open(int p_start, int p_count, int p_flags) = 0; // lock
	virtual void Close(int p_a, int p_b) = 0; // unlock
	virtual void SetModifiable() = 0;
	virtual void SetDirectAccess(int p_flag) = 0; // select / deselect
	int m_unk0x04;    // 0x04
	int m_unk0x08;    // 0x08
	int m_unk0x0c;    // 0x0c
	short* m_unk0x10; // 0x10 first index
};

#endif // SEAVIEWS_H
