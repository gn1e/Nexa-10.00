#pragma once

// For creative, make all playlists false, and make creative true.

class Playlists {
public:
    bool bSolos = true;
    bool bDuos = false;

    class Arena {
    public:
        bool bSolos = false;
    } Arena;
};

class Settings {
public:
    bool bLategame = false;
    bool bZoneWars = false;
    bool bCreative = true;
    bool bInfiniteMaterials = true;
};

inline Playlists PlaylistInfo;
inline Settings SettingsInfo;