#pragma once
#include "../../framework.h"

namespace Creative {
	void ServerTeleportToPlaygroundLobbyIsland(AFortPlayerControllerAthena* Controller)
	{
		if (!Controller) {
			return;
		}

		if (!SettingsInfo.bCreative)
			return;

		auto* World = UWorld::GetWorld();
		auto* GameMode = Cast<AFortGameModeAthena>(World->AuthorityGameMode);
		auto* GameState = Cast<AFortGameStateAthena>(GameMode->GameState);
		auto* Pawn = Controller->GetPlayerPawn();

		FVector TargetLocation;
		FRotator TargetRotation;

		if (Controller->WarmupPlayerStart)
		{
			TargetLocation = Controller->WarmupPlayerStart->K2_GetActorLocation();
			TargetRotation = Controller->WarmupPlayerStart->K2_GetActorRotation();
		}
		else
		{
			AActor* StartActor = GameMode->ChoosePlayerStart(Controller);
			if (StartActor)
			{
				TargetLocation = StartActor->K2_GetActorLocation();
				TargetRotation = StartActor->K2_GetActorRotation();
			}
			else
			{
				return;
			}
		}

		Pawn->K2_TeleportTo(TargetLocation, TargetRotation);
		Controller->bBuildFree = false;
	}

	void TeleportPlayerToLinkedVolume(AFortAthenaCreativePortal* Portal, FFrame& Stack)
	{
		AFortPlayerPawn* PlayerPawn = nullptr;
		bool bUseSpawnTags;

		Stack.StepCompiledIn(&PlayerPawn);
		Stack.StepCompiledIn(&bUseSpawnTags);
		Stack.IncrementCode();

		if (!Portal || !Portal->LinkedVolume || !PlayerPawn)
		{
			return;
		}

		auto Loc = Portal->LinkedVolume->K2_GetActorLocation();
		Loc.Z = 10000;

		PlayerPawn->K2_TeleportTo(Loc, FRotator());
		PlayerPawn->BeginSkydiving(false);

		// give phone here??????

		if (AFortPlayerControllerAthena* Controller = Cast<AFortPlayerControllerAthena>(PlayerPawn->Controller))
		{
			if (Controller->PlayerState)
			{
				Controller->bBuildFree = true;
			}
			else
			{
				UE_LOG(LogGameplay, Warning, "invalid playerstate!!!!");
			}
		}
		else
		{
			UE_LOG(LogGameplay, Warning, "invalid controller!!!");
		}
	}
	
	void HookAll() {
		Hooking::Hook(ImageBase(0x378140), ServerTeleportToPlaygroundLobbyIsland, nullptr);
		Hooking::Hook(ImageBase(0x1cd1630), TeleportPlayerToLinkedVolume, nullptr);
	}
}