#pragma once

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
    bool bZoneWars = true;
    bool bInfiniteMaterials = true;
};

inline Playlists PlaylistInfo;
inline Settings SettingsInfo;