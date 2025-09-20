#pragma once
#include "../../framework.h"

namespace Building {
	static bool (*CantBuild)(UWorld*, UObject*, FVector, FRotator, char, void*, char*) = decltype(CantBuild)(ImageBase(0x15e3500));
	void ServerCreateBuildingActor(AFortPlayerControllerAthena* PC, FCreateBuildingActorData& CreateBuildingData) {
		auto Class = PC->BroadcastRemoteClientInfo->RemoteBuildableClass;
		TArray<AActor*> BuildingActorsToDestroy;
		char Result;
		if (!CantBuild(UWorld::GetWorld(), Class, CreateBuildingData.BuildLoc, CreateBuildingData.BuildRot, CreateBuildingData.bMirrored, &BuildingActorsToDestroy, &Result))
		{
			for (int i = 0; i < BuildingActorsToDestroy.Num(); i++)
			{
				BuildingActorsToDestroy[i]->K2_DestroyActor();
			}
			BuildingActorsToDestroy.Free();
			if (auto NewBuilding = SpawnActor<ABuildingSMActor>(Class, CreateBuildingData.BuildLoc, CreateBuildingData.BuildRot))
			{
				NewBuilding->InitializeKismetSpawnedBuildingActor(NewBuilding, PC, true);
				NewBuilding->bPlayerPlaced = true;
				auto PlayerState = Cast<AFortPlayerStateAthena>(PC->PlayerState);
				if (PlayerState)
				{
					NewBuilding->Team = EFortTeam(PlayerState->TeamIndex);
					NewBuilding->TeamIndex = PlayerState->TeamIndex;
					NewBuilding->OnRep_Team();
				}
				//if (!PC->bBuildFree) Inventory::RemoveItem(PC, GetFortKismet()->K2_GetResourceItemDefinition(NewBuilding->ResourceType), 10);
			}
		}
	}

	void HookAll() {
		//Hooking::Hook(ImageBase(0x10E9D530), ServerCreateBuildingActor, (void**)&CantBuild);
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 544, ServerCreateBuildingActor);
	}
}