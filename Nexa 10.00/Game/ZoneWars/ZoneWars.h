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
}