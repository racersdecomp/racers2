#ifndef UNK554470_H
#define UNK554470_H

#include "gamemanager.h"
class cSecondaryManager;

// The secondary manager (cSecondaryManager, gameflow.h; the Game Manager member at 0x554470 =
// gamemanager.h gTheGameManager.m_pSecondaryManager). The units below read it through this inline accessor: the original
// loads the object before the call arguments at these sites (an inline accessor returning the
// pointer). The old cUnk0x554470 view of it is folded (sic5).
#include "hudwidget.h" // includes gameflow.h (cSecondaryManager)

inline cSecondaryManager* FUN_inline_Unk554470() { return gTheGameManager.m_pSecondaryManager; }

#endif // UNK554470_H
