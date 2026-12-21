#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

// The object behind the pointer at 0x53e3bc is the settings part of the Game Manager
// (sGameData, Game Data.h: manager +0x130; the pointer is defined in Game Control.cpp). This
// header only forward-declares it, for headers that cannot include Game Data.h.
struct sGameData;


#endif // GAMESETTINGS_H
