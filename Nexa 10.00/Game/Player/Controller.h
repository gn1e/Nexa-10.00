#pragma once
#include "../../framework.h"
#include "../Abilities/Abilities.h"

static void* (*ApplyCharacterCustomization)(void*, void*) = decltype(ApplyCharacterCustomization)(ImageBase(0x1a714c0));
void ServerAcknowledgePossesion(AFortPlayerController* Controller, APawn* Pawn)
{
    Controller->AcknowledgedPawn = Pawn;
	ApplyCharacterCustomization(Controller->PlayerState, Pawn);
}

void (*ServerReadyToStartMatchOG)(AFortPlayerControllerAthena* PC);
void ServerReadyToStartMatch(AFortPlayerControllerAthena* PC)
{
	auto PlayerState = (AFortPlayerStateAthena*)PC->PlayerState;
	AFortGameModeAthena* GameMode = (AFortGameModeAthena*)UWorld::GetWorld()->AuthorityGameMode;
	AFortGameStateAthena* GameState = (AFortGameStateAthena*)UWorld::GetWorld()->GameState;

	// add ability and inventory stuff here

	return ServerReadyToStartMatchOG(PC);
}

namespace Controller
{
	void HookAll()
	{
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 0x840, ServerAcknowledgePossesion);
	}
}