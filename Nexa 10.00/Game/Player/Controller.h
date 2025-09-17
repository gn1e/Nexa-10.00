#pragma once
#include "../../framework.h"
#include "../Abilities/Abilities.h"

static void* (*ApplyCharacterCustomization)(void*, void*) = decltype(ApplyCharacterCustomization)(ImageBase(0x1a714c0));
void ServerAcknowledgePossesion(AFortPlayerControllerAthena* Controller, APawn* Pawn)
{
	Controller->AcknowledgedPawn = Pawn;
	Abilities::GiveFortAbilitySet(Controller);
	ApplyCharacterCustomization(Controller->PlayerState, Pawn);
	AFortGameModeAthena* Gamemode = (AFortGameModeAthena*)UWorld::GetWorld()->AuthorityGameMode;
	if (!Gamemode)
	{
		UE_LOG(LogGameplay, Error, "AuthorityGameMode cast to AFortGameModeAthena failed!");
		return;
	}
	
	for (int i = 0; i < Gamemode->StartingItems.Num(); i++)
	{
		auto& Item = Gamemode->StartingItems[i].Item;
		int Count = Gamemode->StartingItems[i].Count;

		Inventory::GiveItem(Controller, Item, Count);
	}

	if (!Controller->CosmeticLoadoutPC.Pickaxe)
	{
		UE_LOG(LogGameplay, Error, "Pickaxe not found in CosmeticLoadoutPC, forcing return to main menu");
		Controller->ClientReturnToMainMenu(L"[NEXA]\nAn issue has occured, please make a ticket in the support server.");
	}
	else
	{
		Inventory::GiveItem(Controller, Controller->CosmeticLoadoutPC.Pickaxe->WeaponDefinition);
	}
}

void ServerExecuteInventoryItemHook(AFortPlayerControllerAthena* PC, FGuid Guid)
{
	if (!PC)
	{
		UE_LOG(LogGameplay, Error, "PC is nullptr!");
		return;
	}
	if (!PC->Pawn)
	{
		UE_LOG(LogGameplay, Error, "PC->Pawn is nullptr!");
		return;
	}
	if (PC->IsInAircraft())
	{
		UE_LOG(LogGameplay, Error, "PC is still in aircraft!");
		return;
	}

	for (size_t i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		auto& ItemEntry = PC->WorldInventory->Inventory.ReplicatedEntries[i];

		if (ItemEntry.ItemGuid.A == Guid.A &&
			ItemEntry.ItemGuid.B == Guid.B &&
			ItemEntry.ItemGuid.C == Guid.C &&
			ItemEntry.ItemGuid.D == Guid.D)
		{
			UFortWeaponItemDefinition* WeaponDefToEquip = nullptr;

			if (auto WeaponDef = Cast<UFortWeaponItemDefinition>(ItemEntry.ItemDefinition))
			{
				WeaponDefToEquip = WeaponDef;
			}
			else if (auto Gadget = Cast<UFortGadgetItemDefinition>(ItemEntry.ItemDefinition))
			{
				WeaponDefToEquip = Gadget->GetWeaponItemDefinition();
			}
			else if (auto DecoDef = Cast<UFortDecoItemDefinition>(ItemEntry.ItemDefinition))
			{
				PC->MyFortPawn->PickUpActor(nullptr, DecoDef);

				if (PC->MyFortPawn->CurrentWeapon)
				{
					PC->MyFortPawn->CurrentWeapon->ItemEntryGuid = Guid;

					if (auto ContextTrapTool = Cast<AFortDecoTool_ContextTrap>(PC->MyFortPawn->CurrentWeapon))
					{
						ContextTrapTool->ContextTrapItemDefinition = Cast<UFortContextTrapItemDefinition>(ItemEntry.ItemDefinition);
					}
				}

				WeaponDefToEquip = DecoDef;
			}

			if (WeaponDefToEquip)
			{
				PC->MyFortPawn->EquipWeaponDefinition(WeaponDefToEquip, Guid);
			}
			else
			{
				UE_LOG(LogGameplay, Error, "Failed to find a WeaponDef to equip!");
			}

			break;
		}
	}
}

static FGameplayAbilitySpecHandle (*GiveAbilityAndActivateOnce)(UAbilitySystemComponent* ASC, FGameplayAbilitySpecHandle*, FGameplayAbilitySpec) = decltype(GiveAbilityAndActivateOnce)(ImageBase(0x90ef60));
static void (*AbilitySpecConstructor)(SDK::FGameplayAbilitySpec*, SDK::UGameplayAbility*, int, int, SDK::UObject*) = decltype(AbilitySpecConstructor)(ImageBase(0x9332c0));
void ServerPlayEmoteItem(AFortPlayerControllerAthena* PC, UFortMontageItemDefinitionBase* EmoteAsset, float)
{
	if (!PC || !EmoteAsset)
		return;

	if (EmoteAsset->IsA(UAthenaDanceItemDefinition::StaticClass()))
	{
		if (auto Pawn = PC->MyFortPawn)
		{
			if (auto DanceItemDefinition = reinterpret_cast<UAthenaDanceItemDefinition*>(EmoteAsset))
			{
				Pawn->bMovingEmote = DanceItemDefinition->bMovingEmote;
				Pawn->bMovingEmoteForwardOnly = DanceItemDefinition->bMoveForwardOnly;
				Pawn->EmoteWalkSpeed = DanceItemDefinition->WalkForwardSpeed;
			}
		}
	}

	static UClass* EmoteAbilityClass = StaticLoadObject<UClass>("/Game/Abilities/Emotes/GAB_Emote_Generic.GAB_Emote_Generic_C");
	static UClass* SprayAbilityClass = StaticLoadObject<UClass>("/Game/Abilities/Sprays/GAB_Spray_Generic.GAB_Spray_Generic_C");

	if (!EmoteAbilityClass || !SprayAbilityClass)
		return;
	
	FGameplayAbilitySpec Spec{};
	UGameplayAbility* AbilityToGive = nullptr;

	if (EmoteAsset->IsA(UAthenaSprayItemDefinition::StaticClass()))
	{
		AbilityToGive = reinterpret_cast<UGameplayAbility*>(SprayAbilityClass->DefaultObject);
	}
	else
	{
		AbilityToGive = reinterpret_cast<UGameplayAbility*>(EmoteAbilityClass->DefaultObject);
	}

	AbilitySpecConstructor(&Spec, AbilityToGive, 1, -1, EmoteAsset);
	GiveAbilityAndActivateOnce(reinterpret_cast<AFortPlayerStateAthena*>(PC->PlayerState)->AbilitySystemComponent,&Spec.Handle,Spec);
}

void (*ResetMovingEmoteOG)(AFortPawn* Pawn);
void ResetMovingEmote(AFortPawn* Pawn)
{
	if (!Pawn)
		return;

	Pawn->bMovingEmote = false;
	Pawn->bMovingEmoteForwardOnly = false;

	return ResetMovingEmoteOG(Pawn);
}

void (*ServerReadyToStartMatchOG)(AFortPlayerControllerAthena* PC);
void ServerReadyToStartMatch(AFortPlayerControllerAthena* PC)
{
	//auto PlayerState = (AFortPlayerStateAthena*)PC->PlayerState;
	//AFortGameModeAthena* GameMode = (AFortGameModeAthena*)UWorld::GetWorld()->AuthorityGameMode;
	//AFortGameStateAthena* GameState = (AFortGameStateAthena*)UWorld::GetWorld()->GameState;
	
	return ServerReadyToStartMatchOG(PC);
}

namespace Controller
{
	void HookAll()
	{
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 507, ServerExecuteInventoryItemHook);
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 444, ServerPlayEmoteItem);
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 264, ServerAcknowledgePossesion);
		Hooking::Hook(ImageBase(0xB0E900), ResetMovingEmote, (void**)&ResetMovingEmoteOG);
	}
}