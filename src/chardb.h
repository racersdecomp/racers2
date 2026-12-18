#ifndef CHARDB_H
#define CHARDB_H

#include "objectlist.h"
#include "name.h"

class cModel;

// Unit 0x44cc60 - 0x44e320: the character part database (gTheGameManager.m_pBodypartManager). Eight text lists
// ("head model names", "torso texture names", ...) name the files of the minifig parts; the loader
// (slot 4, 0x44cd00) builds an array of part records for each list.

// Head / body model record: the file name, a flag word (bit 0 = file name ends in "store", bit 1 =
// model loaded) and the loaded model.
// SIZE 0x88
struct sCharModelPart {
	sFileName m_Name;      // 0x00
	unsigned int m_Flags;  // 0x80
	cModel* m_pModel;       // 0x84
};

// Texture record: the file name and the renderer's texture handle.
// SIZE 0x84
struct sCharTexturePart {
	sFileName m_Name; // 0x00
	int m_Texture;    // 0x80
};

#include "characterinfo.h"

// The eight part lists, in loader order (UNSURE-NAME: no PS2 enum; index 0 is the loader's default case).
enum eBodypartList {
	tListHeads = 0,
	tListTorsos = 1,
	tListLegs = 2,
	tListFaces = 3,
	tListAlienHeads = 4,
	tListAlienTorsos = 5,
	tListRamaHeads = 6,
	tListRamaTorsos = 7,
	tListCount = 8
};

// Which part family a head / torso query addresses (UNSURE-NAME: no PS2 enum; anything else is human).
enum eBodypartRace { tRaceHuman = 0, tRaceAlien = 1, tRaceRama = 2 };

// Base name of a part file: no directory, no extension (0x44daa0).
void GetSmallerName(char* p_out, const char* p_path);

// Character database (PS2 cBodypartManager, Minifig Bodyparts.cpp). The base is a cObject (0x58 bytes); slot 4 is
// the loader. Its constructor is inline (PS2 has no out-of-line copy) and is expanded in 0x407250. The eight list
// file names are separate members initialised in the init list: VC6 stores the vptr after the member initialisers
// and before the body, which is where the original stores it (after the eight copies; op68 probe
// build/scratch-op68/vp.cpp: body copies put the vptr first, one struct member gives one block copy).
// SIZE 0x49c
// VTABLE: LEGORACERS2 0x52f584
class cBodypartManager : public cObject {
public:
	cBodypartManager(sInitCObject* p_desc, const sFileName* p_files)
		: cObject(tGeneral, p_desc, 0), m_HeadsFile(p_files[0]), m_TorsosFile(p_files[1]), m_LegsFile(p_files[2]),
		  m_FacesFile(p_files[3]), m_AlienHeadsFile(p_files[4]), m_AlienTorsosFile(p_files[5]),
		  m_RamaHeadsFile(p_files[6]), m_RamaTorsosFile(p_files[7])
	{
	}

	void InitialiseObject(); // slot 4: 0x44cd00, load the eight lists
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; }          // slot 5: 0x403910
	void ShutDownObject() { cObject::ShutDownObject(); } // slot 7, 0x4ba270 (shared jmp thunk; PS2 body, op126 F)
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	int UpdateObject(float p_time) { return 0; } // slot 6: 0x4047a0
	// PS2 multidef: emitted with the vtable in the Game Manager unit.
	// FUNCTION: LEGORACERS2 0x407f30
	virtual int GetObjectSize() { return sizeof(cBodypartManager); } // slot 20

	const sFileName* GetHeadModelName(int p_index, int p_kind); // model record (an sCharModelPart): kind 1 alien, 2 Rama, else human
	int GetTorsoTextureID(int p_index, int p_kind);             // torso texture
	int GetLegTextureID(int p_index);                         // legs texture
	int GetFaceTextureID(int p_group, int p_index);            // face texture
	void CacheAllHeadsThatNeedIt();                                   // load the human head models
	void ClearHeadCache();                                   // release them
	cModel* GetHeadModel(int p_index);                     // loaded head model or 0
	int GetHeadID(char* p_name, int& p_result);   // find a head
	int GetTorsoID(char* p_name, int& p_result);   // find a torso
	int GetLegsID(char* p_name);                  // find legs
	void GetCharacterInfo(char* p_name, sCharacterInfo& p_info); // PS2 signature
	void CacheLegs(int p_index, int p_load);            // legs texture load / release
	void CacheTorso(int p_index, int p_kind, int p_load); // torso texture load / release
	void CacheFace(int p_group, int p_index, int p_load); // face texture load / release
	void CacheAllTheThingsThatNeedCaching();                                   // load the textures of the last nine entries
	void TrashAllTheThingsThatNeedTrashing();                                   // release them

	sFileName m_HeadsFile;            // 0x058 list file names (UNSURE-NAME: field names from the list contents)
	sFileName m_TorsosFile;           // 0x0d8
	sFileName m_LegsFile;             // 0x158
	sFileName m_FacesFile;            // 0x1d8
	sFileName m_AlienHeadsFile;       // 0x258
	sFileName m_AlienTorsosFile;      // 0x2d8
	sFileName m_RamaHeadsFile;        // 0x358
	sFileName m_RamaTorsosFile;       // 0x3d8
	int m_HeadCount;                   // 0x458 number of human heads
	sCharModelPart* m_pHeads;       // 0x45c
	int m_TorsoCount;                   // 0x460 number of human torsos
	sCharTexturePart* m_pTorsos;     // 0x464
	int m_LegCount;                   // 0x468 number of legs
	sCharTexturePart* m_pLegs;     // 0x46c
	int m_FaceGroupCount;                   // 0x470 number of face groups
	int m_FacesPerGroup;                   // 0x474 faces per group (8)
	sCharTexturePart* m_pFaces;     // 0x478
	int m_AlienHeadCount;                   // 0x47c number of alien heads
	sCharModelPart* m_pAlienHeads;       // 0x480
	int m_AlienTorsoCount;                   // 0x484 number of alien torsos
	sCharTexturePart* m_pAlienTorsos;     // 0x488
	int m_RamaHeadCount;                   // 0x48c number of Rama heads
	sCharModelPart* m_pRamaHeads;       // 0x490
	int m_RamaTorsoCount;                   // 0x494 number of Rama torsos
	sCharTexturePart* m_pRamaTorsos;     // 0x498
// PS2 cBodypartManager::~cBodypartManager() (Minifig Bodyparts.cpp, 96 bytes) is absent from the PC function list (no PC body).
};

#endif // CHARDB_H
