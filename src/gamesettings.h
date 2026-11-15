#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

// The object behind the pointer at 0x53e3bc is the settings part of the Game Manager
// (sGameSettings, gamemanager.h: manager +0x130; the pointer is defined in gamemgr.cpp). This
// header only forward-declares it, for headers that cannot include gamemanager.h.
struct sGameSettings;

extern sGameSettings* g_unk0x53e3bc;

#endif // GAMESETTINGS_H
