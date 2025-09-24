#pragma once
#include "../../framework.h"

namespace ZoneWars {
	void SkipBus() {
		// SOMEONE ACTUALLY DO THIS
		static std::vector<FVector> Locations = {
			{ 35000, -60121, 20525 },   // Tilted Towers
		};

		static auto Location = Locations[rand() % Locations.size()];

		AFortGameStateAthena* GameState = (AFortGameStateAthena*)UWorld::GetWorld()->GameState;
		AFortGameModeAthena* GameMode = (AFortGameModeAthena*)UWorld::GetWorld()->AuthorityGameMode;
		auto Aircraft = GameState->GetAircraft(0);

		Aircraft->bHidden = true;

		Location.Z = 300000;
		FAircraftFlightInfo& Flight = Aircraft->FlightInfo;
		Flight.FlightSpeed = 0.01f;
		Flight.FlightStartLocation = (FVector_NetQuantize100)Location;
		Flight.TimeTillFlightEnd = 1.f;
		Flight.TimeTillDropEnd = 1.f;
		Flight.TimeTillDropStart = 1.f;
		const float CurrentTime = GetStatics()->GetTimeSeconds(UWorld::GetWorld());
		Aircraft->DropStartTime = CurrentTime + 1.f;
		Aircraft->DropEndTime = CurrentTime + 1.f;
		GameState->bAircraftIsLocked = false;

	}

	void TeleportToLocation(AFortPlayerControllerAthena* Controller) {
		static std::vector<FVector> AvailableLocations = {
			{ 38556, -54945, 2811 },
			{ 40246, -58111, 3196 },
			{ 33296, -61303, 2044 },
			{ 31879, -61133, 507 },
			{ 33275, -66085, 1275 },
		};

		if (AvailableLocations.empty()) {
			return;
		}

		int Index = rand() % AvailableLocations.size();

		FVector Location = AvailableLocations[Index];
		FRotator Rotation = Controller->GetControlRotation();
		auto Pawn = Controller->Pawn;

		if (Pawn) {
			Pawn->K2_TeleportTo(Location, Rotation);
		}

		AvailableLocations.erase(AvailableLocations.begin() + Index);
	}


	void GiveLoot(AFortPlayerControllerAthena* Controller) {
		// i would like to spawn pickups like actual tilted zone wars but this will do for now.

		static auto* Shotgun = UObject::FindObject<UFortItemDefinition>("WID_Shotgun_Standard_Athena_SR_Ore_T03.WID_Shotgun_Standard_Athena_SR_Ore_T03");
		static auto* AssaultRifle = UObject::FindObject<UFortItemDefinition>("WID_Assault_AutoHigh_Athena_VR_Ore_T03.WID_Assault_AutoHigh_Athena_VR_Ore_T03");
		static auto* Shield = UObject::FindObject<UFortItemDefinition>("Athena_ShieldSmall.Athena_ShieldSmall");
		static auto* Grapple = UObject::FindObject<UFortItemDefinition>("WID_Hook_Gun_VR_Ore_T03.WID_Hook_Gun_VR_Ore_T03");
		static auto* Wood = UObject::FindObject<UFortItemDefinition>("WoodItemData.WoodItemData");
		static auto* Stone = UObject::FindObject<UFortItemDefinition>("StoneItemData.StoneItemData");
		static auto* Metal = UObject::FindObject<UFortItemDefinition>("MetalItemData.MetalItemData");
		static auto* MammothPistol = StaticLoadObject<UFortItemDefinition>("/Game/Athena/Items/Weapons/WID_Pistol_Chrono_Athena_SR.WID_Pistol_Chrono_Athena_SR");

		auto* MammothAmmo = Cast<UFortWeaponItemDefinition>(MammothPistol)->GetAmmoWorldItemDefinition_BP();
		auto* AssaultAmmo = Cast<UFortWeaponItemDefinition>(AssaultRifle)->GetAmmoWorldItemDefinition_BP();
		auto* ShotgunAmmo = Cast<UFortWeaponItemDefinition>(Shotgun)->GetAmmoWorldItemDefinition_BP();
		Inventory::GiveItem(Controller, AssaultRifle, 1, 30);
		Inventory::GiveItem(Controller, Shotgun, 1, 5);
		Inventory::GiveItem(Controller, AssaultAmmo, 9999);
		Inventory::GiveItem(Controller, ShotgunAmmo, 9999);
		Inventory::GiveItem(Controller, MammothPistol, 1, 1);
		Inventory::GiveItem(Controller, MammothAmmo, 50);
		Inventory::GiveItem(Controller, Grapple, 1, 10);
		Inventory::GiveItem(Controller, Shield, 6);
		Inventory::GiveItem(Controller, Wood, 500);
		Inventory::GiveItem(Controller, Stone, 500);
		Inventory::GiveItem(Controller, Metal, 500);
	}
}