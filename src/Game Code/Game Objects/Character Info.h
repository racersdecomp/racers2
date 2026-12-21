#ifndef CHARACTERINFO_H
#define CHARACTERINFO_H

// Result of GetCharacterInfo: the indices of a character's parts (PS2 sCharacterInfo, size 0x10; also the
// player's Character at +0x324 and the save data's StoredCharacters).
struct sCharacterInfo {
	sCharacterInfo() // no parts chosen
	{
		HeadID = 0;
		FaceID = 0;
		TorsoID = 0;
		LegsID = 0;
	}
	sCharacterInfo(int p_head, int p_face, int p_torso, int p_legs) // the given part indices
	{
		HeadID = p_head;
		FaceID = p_face;
		TorsoID = p_torso;
		LegsID = p_legs;
	}

	int HeadID;  // 0x00
	int FaceID;  // 0x04 the head index; -1 / -2 for the alien / Rama heads
	int TorsoID; // 0x08
	int LegsID;  // 0x0c
};

#endif // CHARACTERINFO_H
