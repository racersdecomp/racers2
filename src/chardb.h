#ifndef CHARDB_H
#define CHARDB_H

#include "objectlist.h"
#include "name.h"
#include "model.h"
#include "textparse.h" // cAsciiParser::LineChecker / cAsciiParser::GetNextString (list parser), FUN_0045df40 (prepend), PreCatString (append)

// Unit 0x44cc60 - 0x44e320: the character part database (g_unk0x554494). Eight text lists
// ("head model names", "torso texture names", ...) name the files of the minifig parts; the loader
// (slot 4, 0x44cd00) builds an array of part records for each list.

// Head / body model record: the file name, a flag word (bit 0 = file name ends in "store", bit 1 =
// model loaded) and the loaded model.
// SIZE 0x88
struct sCharModelPart {
	sFileName m_name;      // 0x00
	unsigned int m_flags;  // 0x80
	cModel* m_model;       // 0x84
};

// Texture record: the file name and the renderer's texture handle.
// SIZE 0x84
struct sCharTexturePart {
	sFileName m_name; // 0x00
	int m_texture;    // 0x80
};

// Result of GetCharacterInfo: the indices of a character's parts (PS2 sCharacterInfo, size 0x10; also the
// player's Character at +0x324 and the save data's StoredCharacters).
struct sCharacterInfo {
	int m_headID;  // 0x00
	int m_faceID;  // 0x04 the head index; -1 / -2 for the alien / Rama heads
	int m_torsoID; // 0x08
	int m_legsID;  // 0x0c
};

// Base name of a part file: no directory, no extension (0x44daa0).
void GetSmallerName(char* p_out, const char* p_path);

/// A list file name as the database stores it: plain data, no constructor (the original's inline
// constructor of the Bodypart Manager, 0x407250, copies the names in without constructing them).
// SIZE 0x80
struct sCharDbName {
	char m_name[0x80];
};

// Character database. The base is a cObject (0x58 bytes); the vtable starts at 0x52f584 (slot 4 is
// the loader). The class name is a guess; the layout comes from the loader.
// The object is constructed in 0x407250 as gamemgr.h cGmObj0x9c (which carries the VTABLE annotation);
// the overrides live here so that slot 4 really is the loader (an object built with a plain cObject-derived
// placeholder never loaded the lists, found by tools/rt.sh: torso arrays null -> crash in 0x44e060).
// match-only: __declspec(novtable) and the __forceinline constructor. The original stores the vptr once, AFTER
// the eight name copies (0x407250): the copies are this constructor's (as the PS2 class has them) and the vptr
// store is the derived gamemgr.h cGmObj0x9c's, so this class must not store one of its own; the constructor is
// refused by the inline budget otherwise (nested share inside cGmObj0x9c's constructor, vc6_inlining.md). hdr5
class __declspec(novtable) cBodypartManager : public cObject {
public:
	__forceinline cBodypartManager(sObjectDesc* p_desc, const sFileName* p_files) : cObject(9, p_desc, 0)
	{
		*(sFileName*) &m_names[0] = p_files[0];
		*(sFileName*) &m_names[1] = p_files[1];
		*(sFileName*) &m_names[2] = p_files[2];
		*(sFileName*) &m_names[3] = p_files[3];
		*(sFileName*) &m_names[4] = p_files[4];
		*(sFileName*) &m_names[5] = p_files[5];
		*(sFileName*) &m_names[6] = p_files[6];
		*(sFileName*) &m_names[7] = p_files[7];
	}

	void InitialiseObject(); // slot 4: 0x44cd00, load the eight lists
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; }          // slot 5: 0x403910
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	int UpdateObject(float p_time) { return 0; } // slot 6: 0x4047a0
	virtual int GetObjectSize();                  // slot 20: 0x407f30, the size (0x49c)

	const sFileName* GetHeadModelName(int p_index, int p_kind); // model record (an sCharModelPart): kind 1 alien, 2 Rama, else human
	int GetTorsoTextureID(int p_index, int p_kind);             // torso texture
	int GetLegTextureID(int p_index);                         // legs texture
	int GetFaceTextureID(int p_group, int p_index);            // face texture
	void CacheAllHeadsThatNeedIt();                                   // load the human head models
	void ClearHeadCache();                                   // release them
	cModel* GetHeadModel(int p_index);                     // loaded head model or 0
	int GetHeadID(const char* p_name, int& p_result);   // find a head
	int GetTorsoID(const char* p_name, int& p_result);   // find a torso
	int GetLegsID(const char* p_name);                  // find legs
	void GetCharacterInfo(char* p_name, sCharacterInfo& p_info); // PS2 signature
	void CacheLegs(int p_index, int p_load);            // legs texture load / release
	void CacheTorso(int p_index, int p_kind, int p_load); // torso texture load / release
	void CacheFace(int p_group, int p_index, int p_load); // face texture load / release
	void CacheAllTheThingsThatNeedCaching();                                   // load the textures of the last nine entries
	void TrashAllTheThingsThatNeedTrashing();                                   // release them

	sCharDbName m_names[8];           // 0x058 list file names, in the order head, torso, legs, face,
	                                  //       alien head, alien torso, Rama head, Rama torso
	int m_unk0x458;                   // 0x458 number of human heads
	sCharModelPart* m_unk0x45c;       // 0x45c
	int m_unk0x460;                   // 0x460 number of human torsos
	sCharTexturePart* m_unk0x464;     // 0x464
	int m_unk0x468;                   // 0x468 number of legs
	sCharTexturePart* m_unk0x46c;     // 0x46c
	int m_unk0x470;                   // 0x470 number of face groups
	int m_unk0x474;                   // 0x474 faces per group (8)
	sCharTexturePart* m_unk0x478;     // 0x478
	int m_unk0x47c;                   // 0x47c number of alien heads
	sCharModelPart* m_unk0x480;       // 0x480
	int m_unk0x484;                   // 0x484 number of alien torsos
	sCharTexturePart* m_unk0x488;     // 0x488
	int m_unk0x48c;                   // 0x48c number of Rama heads
	sCharModelPart* m_unk0x490;       // 0x490
	int m_unk0x494;                   // 0x494 number of Rama torsos
	sCharTexturePart* m_unk0x498;     // 0x498
};

#endif // CHARDB_H
