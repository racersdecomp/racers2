#ifndef CHARACTERINFO_H
#define CHARACTERINFO_H

// Result of GetCharacterInfo: the indices of a character's parts (PS2 sCharacterInfo, size 0x10; also the
// player's Character at +0x324 and the save data's StoredCharacters).
struct sCharacterInfo {
	sCharacterInfo() // no parts chosen
	{
		m_headID = 0;
		m_faceID = 0;
		m_torsoID = 0;
		m_legsID = 0;
	}
	sCharacterInfo(int p_head, int p_face, int p_torso, int p_legs) // the given part indices
	{
		m_headID = p_head;
		m_faceID = p_face;
		m_torsoID = p_torso;
		m_legsID = p_legs;
	}

	int m_headID;  // 0x00
	int m_faceID;  // 0x04 the head index; -1 / -2 for the alien / Rama heads
	int m_torsoID; // 0x08
	int m_legsID;  // 0x0c
};

#endif // CHARACTERINFO_H
