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

	for (int i = 0; i < GameMode->StartingItems.Num(); i++)
	{
		auto& Item = GameMode->StartingItems[i].Item;
		Inventory::GiveItem(PC, Item, GameMode->StartingItems[i].Count);
	}

	auto CosmeticLoadoutPickaxe = PC->CosmeticLoadoutPC;
	if (!CosmeticLoadoutPickaxe.Pickaxe) {
		PC->ClientReturnToMainMenu(L"[NEXA]\nAn issue has occured, please make a ticket in the support server.");
	}
	Inventory::GiveItem(PC, CosmeticLoadoutPickaxe.Pickaxe->WeaponDefinition);

	return ServerReadyToStartMatchOG(PC);
}

namespace Controller
{
	void HookAll()
	{
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 0x840, ServerAcknowledgePossesion);
	}
}