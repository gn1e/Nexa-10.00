#pragma once
#include "../../framework.h"

namespace Farming
{
	void (*OnDamageServerOG)(ABuildingActor*, float, FGameplayTagContainer, FVector, FHitResult, AActor*, AActor*, FGameplayEffectContextHandle);
	void OnDamageServer(ABuildingActor* Actor, float Damage, FGameplayTagContainer DamageTags, FVector Momentum, FHitResult HitInfo, AActor* InstigatedBy, AActor* DamageCauser, FGameplayEffectContextHandle a8)
	{
		auto BuildingActor = Cast<ABuildingSMActor>(Actor);
		{
			if (!BuildingActor) return OnDamageServerOG(Actor, Damage, DamageTags, Momentum, HitInfo, InstigatedBy, DamageCauser, a8);
			if (auto PC = Cast<AFortPlayerControllerAthena>(InstigatedBy))
			{
				if (!BuildingActor->bDestroyed && !BuildingActor->bPlayerPlaced)
				{
					if (auto Weapon = Cast<AFortWeapon>(DamageCauser))
					{
						if (Cast<UFortWeaponMeleeItemDefinition>(Weapon->WeaponData))
						{
							bool WeakSpot = Damage == 100.f;
							int ToGive = 0;
							auto Definition = GetFortKismet()->K2_GetResourceItemDefinition(BuildingActor->ResourceType);
							if (Definition)
							{
								ToGive = GetMath()->RandomIntegerInRange(6, 10);
								if (WeakSpot)
									ToGive += GetMath()->RandomIntegerInRange(2, 5);

								PC->ClientReportDamagedResourceBuilding(BuildingActor, BuildingActor->ResourceType, ToGive, false, WeakSpot);

								Inventory::GiveItem(PC, Definition, ToGive);
							}
						}
					}
				}
			}
		}
		return OnDamageServerOG(Actor, Damage, DamageTags, Momentum, HitInfo, InstigatedBy, DamageCauser, a8);
	}

	void HookAll() {
		Hooking::Hook(ImageBase(0x1c602e0), OnDamageServer, (void**)&OnDamageServerOG);
	}
}