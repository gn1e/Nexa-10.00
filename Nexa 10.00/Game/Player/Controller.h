#pragma once
#include "../../framework.h"
#include "../Abilities/Abilities.h"

void ServerAcknowledgePossesion(AFortPlayerController* Controller, APawn* Pawn)
{
    Controller->AcknowledgedPawn = Pawn;
}

namespace Controller
{
	void HookAll()
	{
		Hooking::VFT((void**)GetVFT(AFortPlayerControllerAthena::GetDefaultObj()), 0x840, ServerAcknowledgePossesion);
	}
}