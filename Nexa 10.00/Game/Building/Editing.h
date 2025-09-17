#pragma once
#include "../../framework.h"

namespace Editing {
	void ServerBeginEditingBuildingActor(AFortPlayerController* PC, ABuildingSMActor* BuildingActorToEdit)
	{
		if (!PC || !BuildingActorToEdit) return;

		auto* Pawn = Cast<AFortPlayerPawnAthena>(PC->Pawn);
		if (!Pawn) return;

		static UFortItemDefinition* EditToolDef = StaticFindObject<UFortItemDefinition>(L"/Game/Items/Weapons/BuildingTools/EditTool.EditTool");
		if (!EditToolDef) return;

		if (!Pawn->CurrentWeapon || Pawn->CurrentWeapon->WeaponData != EditToolDef)
		{
			if (auto* EditToolEntry = Inventory::FindItemEntry(PC, EditToolDef))
			{
				PC->ServerExecuteInventoryItem(EditToolEntry->ItemGuid);
			}
		}

		auto* EditTool = Cast<AFortWeap_EditingTool>(Pawn->CurrentWeapon);
		if (EditTool)
		{
			EditTool->EditActor = BuildingActorToEdit;
			EditTool->OnRep_EditActor();
		}

		auto* PlayerStateAthena = Cast<AFortPlayerStateAthena>(PC->PlayerState);
		if (PlayerStateAthena)
		{
			BuildingActorToEdit->EditingPlayer = PlayerStateAthena;
			BuildingActorToEdit->OnRep_EditingPlayer();
		}
	}

	static ABuildingSMActor* (*ReplaceBuildingActor)(ABuildingSMActor*, char, UClass*, int, uint8, bool, AController*) = decltype(ReplaceBuildingActor)(ImageBase(0x13aa010));
	void ServerEditBuildingActor(AFortPlayerControllerAthena* PC, ABuildingSMActor* BuildingActorToEdit, TSubclassOf<ABuildingSMActor> NewClass, uint8 RotationIterations, bool bMirrored)
	{
		if (!PC || !BuildingActorToEdit || !NewClass)
			return;

		ABuildingSMActor* NewBuilding = ReplaceBuildingActor(BuildingActorToEdit, 1, NewClass, BuildingActorToEdit->CurrentBuildingLevel, RotationIterations, bMirrored, PC);

		if (NewBuilding && BuildingActorToEdit)
		{
			NewBuilding->bPlayerPlaced = true;
			if (NewBuilding->bPlayerPlaced == true)
			{
				BuildingActorToEdit->EditingPlayer = nullptr;
				BuildingActorToEdit->OnRep_EditingPlayer();
			}
		}
	}

	void ServerEndEditingBuildingActor(AFortPlayerControllerAthena* PC, ABuildingSMActor* Building)
	{
		if (!PC || !PC->MyFortPawn || !Building || Building->EditingPlayer != (AFortPlayerStateZone*)PC->PlayerState)
			return;

		Building->EditingPlayer = nullptr;
		Building->OnRep_EditingPlayer();

		AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(PC->Pawn);
		if (!PlayerPawn || !PlayerPawn->CurrentWeapon)
			return;


		AFortWeap_EditingTool* EditTool = Cast<AFortWeap_EditingTool>(PlayerPawn->CurrentWeapon);
		if (!EditTool) return;

		EditTool->bEditConfirmed = true;
		EditTool->EditActor = nullptr;
		EditTool->OnRep_EditActor();
	}

	void HookAll() {
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 552, ServerBeginEditingBuildingActor);
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 547, ServerEditBuildingActor);
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 550, ServerEndEditingBuildingActor);
	}
}