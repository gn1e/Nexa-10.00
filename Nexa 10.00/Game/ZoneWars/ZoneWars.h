#pragma once
#include "../../framework.h"

namespace ZoneWars {
	void SkipBus(AFortPlayerControllerAthena* Controller) {
		AFortGameStateAthena* GameState = (AFortGameStateAthena*)UWorld::GetWorld()->GameState;
		AFortGameModeAthena* GameMode = (AFortGameModeAthena*)UWorld::GetWorld()->AuthorityGameMode;
		auto Aircraft = GameState->GetAircraft(0);

		Aircraft->bHidden = true;
		GameState->bAircraftIsLocked = false;
	}

	void TelportToLocation(AFortPlayerControllerAthena* Controller) {
        static std::vector<FVector> Locations = {
			{ 35000, -60121, 20525 },   // Tilted Towers
        };
		auto Pawn = Controller->Pawn;

		Pawn->K2_TeleportTo(Locations[rand() % Locations.size()], Pawn->K2_GetActorRotation());
	}
}