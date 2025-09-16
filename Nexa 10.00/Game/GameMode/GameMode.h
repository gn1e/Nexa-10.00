#pragma once
#include "../../framework.h"

static bool (*ReadyToStartMatchOG)(AFortGameModeAthena*);
bool ReadyToStartMatch(AFortGameModeAthena* GameMode)
{
    AFortGameStateAthena* GameState = (AFortGameStateAthena*)GameMode->GameState;

    static bool bLoadedPlaylist = false;
    static bool bIsListening = false;

    if (!bLoadedPlaylist)
    {
        GameMode->WarmupRequiredPlayerCount = 1;

        static UFortPlaylistAthena* Playlist = UObject::FindObject<UFortPlaylistAthena>("FortPlaylistAthena Playlist_DefaultSolo.Playlist_DefaultSolo");

        GameState->CurrentPlaylistInfo.BasePlaylist = Playlist;
        GameState->CurrentPlaylistInfo.OverridePlaylist = Playlist;
        GameState->CurrentPlaylistInfo.PlaylistReplicationKey++;
        GameState->CurrentPlaylistInfo.MarkArrayDirty();
        GameState->OnRep_CurrentPlaylistInfo();

        GameState->CurrentPlaylistId = Playlist->PlaylistId;
        GameState->OnRep_CurrentPlaylistId();
        GameMode->CurrentPlaylistId = Playlist->PlaylistId;
        GameMode->CurrentPlaylistName = Playlist->PlaylistName;

        GameState->OnRep_CurrentPlaylistInfo();
        GameState->OnRep_CurrentPlaylistId();

        GameMode->GameSession->MaxPlayers = GameState->CurrentPlaylistInfo.BasePlaylist->MaxPlayers;
        GameState->AirCraftBehavior = GameState->CurrentPlaylistInfo.BasePlaylist->AirCraftBehavior;
        GameState->CachedSafeZoneStartUp = GameState->CurrentPlaylistInfo.BasePlaylist->SafeZoneStartUp;

        float TimeSeconds = UGameplayStatics::GetTimeSeconds(UWorld::GetWorld());
        float Duration = 120.f;

        GameState->WarmupCountdownEndTime = TimeSeconds + Duration;
        GameMode->WarmupCountdownDuration = Duration;
        GameState->WarmupCountdownStartTime = TimeSeconds;
        GameMode->WarmupEarlyCountdownDuration = Duration;
        bLoadedPlaylist = true;
    }

    if (!GameState->MapInfo) return false;

    if (GameState->Teams.Num() == 0) return false;

    if (!bIsListening)
    {
        UNetDriver* (*CreateNetDriver)(UEngine*, UWorld*, FName) = decltype(CreateNetDriver)(ImageBase(0x33f0490));
        bool (*InitListen)(UNetDriver*, UWorld*, FURL&, bool, FString&) = decltype(InitListen)(ImageBase(0x6d9070));
        void (*SetWorld)(UNetDriver*, UWorld*) = decltype(SetWorld)(ImageBase(0x315ef10));

        FName GameNetDriver = UKismetStringLibrary::Conv_StringToName(TEXT("GameNetDriver"));
        UNetDriver* NetDriver = CreateNetDriver(UEngine::GetEngine(), UWorld::GetWorld(), GameNetDriver);
        NetDriver->World = UWorld::GetWorld();
        NetDriver->NetDriverName = GameNetDriver;

        FString Error;
        FURL URL;
        URL.Port = 7777;

        InitListen(NetDriver, UWorld::GetWorld(), URL, false, Error);
        SetWorld(NetDriver, UWorld::GetWorld());

        UWorld::GetWorld()->NetDriver = NetDriver;

        for (int i = 0; i < UWorld::GetWorld()->LevelCollections.Num(); i++)
        {
            UWorld::GetWorld()->LevelCollections[i].NetDriver = NetDriver;
        }

        GameMode->bWorldIsReady = true;

        SetConsoleTitleA("Nexa 10.00 || Listening!");
        bIsListening = true;
    }

    return ReadyToStartMatchOG(GameMode);
}

APawn* SpawnDefaultPawnFor(AGameMode* GameMode, AFortPlayerController* NewPlayer, AActor* SpawnLocation)
{
    if (NewPlayer->Pawn)
        return 0;

    AFortPlayerControllerAthena* PC = (AFortPlayerControllerAthena*)NewPlayer;
    AActor* StartSpot = GameMode->FindPlayerStart(NewPlayer, L""); 
    FTransform Transform = StartSpot->GetTransform();

    auto NewPawn = GameMode->SpawnDefaultPawnAtTransform(NewPlayer, Transform);

    Abilities::GiveFortAbilitySet(NewPlayer);

    AFortGameModeAthena* BLAHAHDFJKASDHFKJDFHSj = (AFortGameModeAthena*)UWorld::GetWorld()->AuthorityGameMode;
    
    for (int i = 0; i < BLAHAHDFJKASDHFKJDFHSj->StartingItems.Num(); i++)
    {
        auto& Item = BLAHAHDFJKASDHFKJDFHSj->StartingItems[i].Item;
        Inventory::GiveItem(PC, Item, BLAHAHDFJKASDHFKJDFHSj->StartingItems[i].Count);
    }

    auto CosmeticLoadoutPickaxe = PC->CosmeticLoadoutPC;
    if (!CosmeticLoadoutPickaxe.Pickaxe) {
        PC->ClientReturnToMainMenu(L"[NEXA]\nAn issue has occured, please make a ticket in the support server.");
    }

    Inventory::GiveItem(PC, CosmeticLoadoutPickaxe.Pickaxe->WeaponDefinition);

    return NewPawn;
}

namespace GameMode
{
    void HookAll()
    {
        Hooking::Hook(ImageBase(0x11c1060), ReadyToStartMatch, (void**)&ReadyToStartMatchOG);
        Hooking::Hook(ImageBase(0x11c8510), SpawnDefaultPawnFor, nullptr);
    }
}
