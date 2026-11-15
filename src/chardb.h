#ifndef CHARDB_H
#define CHARDB_H

#include "objectlist.h"
#include "name.h"
#include "model.h"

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

// Result of FUN_0044df70: the indices of a character's parts.
struct sCharPartIndices {
	int m_unk0x00; // 0x00 head index
	int m_unk0x04; // 0x04 -1 / -2 for the alien / Rama heads
	int m_unk0x08; // 0x08 torso index
	int m_unk0x0c; // 0x0c legs index
};

// Base name of a part file: no directory, no extension (0x44daa0).
void FUN_0044daa0(char* p_out, const char* p_path);

// Character database. The base is a cObject (0x58 bytes); the vtable starts at 0x52f584 (slot 4 is
// the loader). The class name is a guess; the layout comes from the loader.
class cUnk0x554494 : public cObject {
public:
	void FUN_004a2f10(); // slot 4: 0x44cd00, load the eight lists

	const sFileName* FUN_0044d870(int p_index, int p_kind); // model record (an sCharModelPart): kind 1 alien, 2 Rama, else human
	int FUN_0044d8c0(int p_index, int p_kind);             // torso texture
	int FUN_0044d920(int p_index);                         // legs texture
	int FUN_0044d940(int p_group, int p_index);            // face texture
	void FUN_0044d970();                                   // load the human head models
	void FUN_0044d9e0();                                   // release them
	cModel* FUN_0044da70(int p_index);                     // loaded head model or 0
	int FUN_0044db00(const char* p_name, int* p_result);   // find a head
	int FUN_0044dcf0(const char* p_name, int* p_result);   // find a torso
	int FUN_0044dec0(const char* p_name);                  // find legs
	void FUN_0044df70(const char* p_name, sCharPartIndices* p_out);
	void FUN_0044dfe0(int p_index, int p_load);            // legs texture load / release
	void FUN_0044e060(int p_index, int p_kind, int p_load); // torso texture load / release
	void FUN_0044e190(int p_group, int p_index, int p_load); // face texture load / release
	void FUN_0044e210();                                   // load the textures of the last nine entries
	void FUN_0044e290();                                   // release them

	sFileName m_names[8];             // 0x058 list file names, in the order head, torso, legs, face,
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

// File name helpers of the list parser (0x45df40: p_name = p_prefix + p_name; 0x45dfd0: append).
void FUN_0045df40(char* p_name, const char* p_prefix);
void FUN_0045dfd0(char* p_name, const char* p_suffix);

#endif // CHARDB_H
