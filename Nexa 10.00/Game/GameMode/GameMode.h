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

        UFortPlaylistAthena* Playlist = nullptr;

        if (PlaylistInfo.bSolos) {
            Playlist = UObject::FindObject<UFortPlaylistAthena>("FortPlaylistAthena Playlist_DefaultSolo.Playlist_DefaultSolo");
        }
        else if (PlaylistInfo.bDuos) {
            Playlist = UObject::FindObject<UFortPlaylistAthena>("FortPlaylistAthena Playlist_DefaultDuo.Playlist_DefaultDuo");
        }
        else if (PlaylistInfo.Arena.bSolos) {
            Playlist = UObject::FindObject<UFortPlaylistAthena>("FortPlaylistAthena Playlist_ShowdownAlt_Solo.Playlist_ShowdownAlt_Solo");
        }
        else if (SettingsInfo.bCreative) {
            Playlist = UObject::FindObject<UFortPlaylistAthena>("FortPlaylistAthena Playlist_PlaygroundV2.Playlist_PlaygroundV2");
        }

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
        GameState->bGameModeWillSkipAircraft = true;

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
        TArray<AActor*> FloorLootActors;
        static UClass* FloorlootClass = StaticLoadObject<UClass>("/Game/Athena/Environments/Blueprints/Tiered_Athena_FloorLoot_01.Tiered_Athena_FloorLoot_01_C");
        UGameplayStatics::GetAllActorsOfClass(UWorld::GetWorld(), FloorlootClass, &FloorLootActors);

        for (int i = 0; i < FloorLootActors.Num(); i++) {
            auto Container = (ABuildingContainer*)FloorLootActors[i];
            auto Entrys = Looting::GetItems(Container->SearchLootTierGroup);
            Container->K2_GetActorLocation().Z + 50;

            for (auto& item : Entrys) {
                Inventory::SpawnPickup(Container->K2_GetActorLocation(), item.ItemDefinition, item.Count, -1);

                UFortWeaponRangedItemDefinition* Item = (UFortWeaponRangedItemDefinition*)item.ItemDefinition;
            }
            Container->K2_DestroyActor();
        }

        TArray<AActor*> WarmupActors;
        UClass* SpawnerClass = StaticLoadObject<UClass>("/Game/Athena/Environments/Blueprints/Tiered_Athena_FloorLoot_Warmup.Tiered_Athena_FloorLoot_Warmup_C");
        GetStatics()->GetAllActorsOfClass(UWorld::GetWorld(), SpawnerClass, &WarmupActors);

        for (size_t i = 0; i < WarmupActors.Num(); i++)
        {
            auto Container = (ABuildingContainer*)WarmupActors[i];
            auto Entrys = Looting::GetItems(Container->SearchLootTierGroup);
            Container->K2_GetActorLocation().Z + 50;

            for (auto& item : Entrys) {
                Inventory::SpawnPickup(Container->K2_GetActorLocation(), item.ItemDefinition, item.Count, -1);
            }
            Container->K2_DestroyActor();
        }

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
		UE_LOG(LogGameMode, Log, "Listening on port 7777!");
        bIsListening = true;
    }

    return ReadyToStartMatchOG(GameMode);
}

APawn* SpawnDefaultPawnFor(AGameMode* GameMode, AFortPlayerController* NewPlayer, AActor* SpawnLocation)
{
    if (NewPlayer->Pawn)
    {
        UE_LOG(LogGameplay, Error, "NewPlayer already has a pawn!");
        return nullptr;
    }

    AFortPlayerControllerAthena* PC = (AFortPlayerControllerAthena*)NewPlayer;

    AActor* StartSpot = GameMode->FindPlayerStart(NewPlayer, L"");
    if (!StartSpot)
    {
        UE_LOG(LogGameplay, Error, "No valid StartSpot found!");
        return nullptr;
    }

    FTransform Transform = StartSpot->GetTransform();

    
    AFortGameModeAthena* Gamemode = (AFortGameModeAthena*)UWorld::GetWorld()->AuthorityGameMode;
    if (!Gamemode)
    {
        UE_LOG(LogGameplay, Error, "AuthorityGameMode cast to AFortGameModeAthena failed!");
        return nullptr;
    }
	
    for (int i = 0; i < Gamemode->StartingItems.Num(); i++)
    {
        auto& Item = Gamemode->StartingItems[i].Item;
        int Count = Gamemode->StartingItems[i].Count;

        Inventory::GiveItem(PC, Item, Count);
    }

    if (!PC->CosmeticLoadoutPC.Pickaxe)
    {
        UE_LOG(LogGameplay, Error, "Pickaxe not found in CosmeticLoadoutPC, forcing return to main menu");
        NewPlayer->ClientReturnToMainMenu(L"[NEXA]\nAn issue has occured, please make a ticket in the support server.");
    }
    else
    {
        Inventory::GiveItem(PC, PC->CosmeticLoadoutPC.Pickaxe->WeaponDefinition);
    }

    auto NewPawn = GameMode->SpawnDefaultPawnAtTransform(NewPlayer, Transform);
    if (!NewPawn)
    {
        UE_LOG(LogGameplay, Error, "Failed to spawn pawn!");
        return nullptr;
    }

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
