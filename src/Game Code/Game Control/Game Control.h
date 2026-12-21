#ifndef GAMEMGR_H
#define GAMEMGR_H

#include "Engine/Terrain/Terrain.h"

#include "Engine/Objects/Object Control.h"
#include "Engine/Render/Layers.h" // cWorld, the base of cLegoWorld
#include "Game Code/Overlay/Loading Screens.h"     // cLoadingScreensManager (0xd4)

class cTextString;
struct sTextStringProps;

// The "Game Manager" object (gTheGameManager) and the helpers that set up and tear down a race. Only the
// structures those helpers touch are declared here; the manager class itself is in Game Data.h.

// One entry of cCredits::m_items. Its methods take the entry's address as this, so the previous entry is
// at this[-1]. PS2 sCreditsString; Create / GetBottom / FitToScreenWidth are our names (UNSURE-NAME).
struct sCreditsString {
	inline void Create(int p_id, const sTextStringProps* p_desc, float p_delta, int p_flag); // create a text under the previous one
	inline float GetBottom();                                                                    // bottom edge of the text
	inline void FitToScreenWidth();                                                                     // shrink it to fit the screen

	cTextString* m_pText; // 0x00
};

// The overlay texts of a credits screen: count, pointers, a scroll window and an active flag. PS2 cCredits.
// SIZE 0x2f0
class cCredits {
public:
	cCredits()
	{
		for (int i = 0; i < 180; i++) {
			m_Items[i].m_pText = 0;
		}

		m_Count = 0;
		m_Active = 0;
	}

	void Stop(); // free the texts

	// A member of its own: the original calls InitText here, and c2 refuses to expand that inline only below another
	// inline (no PS2 symbol). UNSURE-NAME
	void Start() // create the texts and move them below the window
	{
		if (m_Active == 0) {
			InitText();
			float bottom = m_Top + 1.0f;
			m_Active = 1;
			float dy = bottom - m_Items[0].m_pText->Desc.Position.m_Y;
			sCreditsString* item = m_Items;
			for (int i = 0; i < m_Count; item++, i++) {
				sPoint delta(0.0f, dy);
				item->m_pText->MovePosition(delta);
				item->m_pText->SetVisibility(0);
			}
		}
	}

	void InitText(); // credits: create the texts (Race Control.cpp)

	int m_Count;                 // 0x00
	sCreditsString m_Items[180]; // 0x04
	float m_Top;            // 0x2d4 top of the first text
	sPoint m_WindowMin;            // 0x2d8 visible window, top left (texts whose bottom edge is above m_y are hidden)
	sPoint m_WindowMax;            // 0x2e0 visible window, bottom right (texts whose top edge is below m_y are hidden)
	float m_ScrollStep;            // 0x2e8 scroll step per frame
	int m_Active;                // 0x2ec
};

// One object record of a world file (.WRL): the record header (tag 'OBMG', class name), the description
// size, then the description itself (m_descSize bytes, of which only the common head is typed here).
struct sGmWorldRecord {
	sObjectRecordHeader m_Header; // 0x00
	int m_DescSize;               // 0x20
	sObjectDesc m_Desc;           // 0x24 (variable size)
};

// The world object that is created for a race (0x345c bytes, constructed by 0x49ae10): it loads a
// world file (slot 4, 0x49ae80) and creates and initialises its objects by layer (0x49b190, 0x49b340).
// SIZE 0x345c
// VTABLE: LEGORACERS2 0x534ac8
class cLegoWorld : public cWorld {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cLegoWorld(sFileName& p_name); // 0x49ae10: p_name points to a 0x80-byte file name

	void InitialiseObject(); // vtable+0x10, 0x49ae80: load the world file
	void ShutDownObject(); // vtable+0x1c, 0x49b120: shut down

	void LoadLayerMask(const String24& p_name, int p_a); // push a frame: create the objects of a layer
	void RemoveLayerMask(const String24& p_name);         // pop a frame: delete its objects
	void InitialiseGameObjects(float p_from, float p_to);      // initialise the objects of every frame
	void ShutdownGameObjects();                              // shut down the objects of every frame

	// One frame of the nested load stack (0x24 bytes): the layer name, then the objects it owns.
	struct sFrame {
		String24 m_Name; // 0x00 layer name ("Static", "Track 1", "Foyer", ...)
		int m_First;    // 0x18 index of its first object in the object list
		int m_Count;    // 0x1c number of objects it owns
		int m_Universal; // 0x20 wanted state of layer bit 0xfd (1 for "Static"). PS2 Universal
	};

	// m_fileName (0x58, from the base): the world file name
	sGmWorldRecord* pWorldFile;  // 0xd8 the kept records, copied together
	int NumObjects;                // 0xdc
	sGmWorldRecord* pObjInits[0xc80]; // 0xe0 pointers into pWorldFile
	cLayerManager* pLayerManager;   // 0x32e0 created from the record named "ceLayerManager"
	int NumObjectsLoaded;                // 0x32e4
	cObject** ppLoadedObjects;             // 0x32e8 objects in creation order
	cObject** ppSortedObjects;       // 0x32ec the same, stably sorted by type category
	int NumLayerMasksLoaded;                 // 0x32f0
	sFrame LoadedLayerMasks[10];             // 0x32f4
};

// Instance: stubs_g6.h (inline, cCinematicDirector::Instance).
void Delete();

// An object with a player index at 0x58 (a cObject subclass).




int GetPathDriveType(const char* p_path); // drive type of the path root (4 = CD-ROM). UNSURE-NAME

extern char g_registryPath[0x100];
extern char LocalisationFileExtensions[9][4];

extern sFileName LocalisationFileRootName;

#endif // GAMEMGR_H
