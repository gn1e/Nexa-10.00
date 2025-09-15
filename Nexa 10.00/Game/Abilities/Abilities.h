#pragma once
#include "../../framework.h"

static inline bool (*InternalTryActivateAbility)(UAbilitySystemComponent*, FGameplayAbilitySpecHandle, FPredictionKey, UGameplayAbility**, void*, const FGameplayEventData*) = reinterpret_cast<decltype(InternalTryActivateAbility)>(ImageBase(0x910620));
namespace Abilities {
	FGameplayAbilitySpec* FindAbilitySpecFromHandle(UAbilitySystemComponent* AbilitySystemComponent, FGameplayAbilitySpecHandle Handle) {
		for (int i = 0; i < AbilitySystemComponent->ActivatableAbilities.Items.Num(); i++) {
			auto& Spec = AbilitySystemComponent->ActivatableAbilities.Items[i];
			if (Spec.Handle.Handle == Handle.Handle) {
				if (!Spec.PendingRemove) {
					return &Spec;
				}
			}
		}
		return nullptr;
	}

	void InternalServerTryActivateAbility(UAbilitySystemComponent* AbilitySystemComponent, FGameplayAbilitySpecHandle Handle, bool InputPressed, const struct FPredictionKey& InPredictionKey, FGameplayEventData* TriggerEventData)
	{
		FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(AbilitySystemComponent, Handle);
		if (!Spec) {
			return AbilitySystemComponent->ClientActivateAbilityFailed(Handle, InPredictionKey.Current);

		}
		UGameplayAbility* AbilityToActivate = Spec->Ability;

		if (!AbilityToActivate)
		{
			return AbilitySystemComponent->ClientActivateAbilityFailed(Handle, InPredictionKey.Current);
		}

		UGameplayAbility* InstancedAbility = nullptr;
		Spec->InputPressed = true;

		if (!InternalTryActivateAbility(AbilitySystemComponent, Handle, InPredictionKey, &InstancedAbility, nullptr, TriggerEventData)) {
			AbilitySystemComponent->ClientActivateAbilityFailed(Handle, InPredictionKey.Current);
			Spec->InputPressed = false;

			AbilitySystemComponent->ActivatableAbilities.MarkItemDirty(*Spec);
		}
	}

	void GiveFortAbilitySet(AController* Controller)
	{
		// AbilitySet code

		FGameplayAbilitySpecHandle* (*GiveAbility)(UAbilitySystemComponent * Component, FGameplayAbilitySpecHandle*, const FGameplayAbilitySpec&) = decltype(GiveAbility)(ImageBase(0x90ee40));
		static UFortAbilitySet* AbilitySet = StaticFindObject<UFortAbilitySet>(L"/Game/Abilities/Player/Generic/Traits/DefaultPlayer/GAS_AthenaPlayer.GAS_AthenaPlayer");

		for (auto& GA : AbilitySet->GameplayAbilities)
		{
			FGameplayAbilitySpec Spec{ -1,-1,-1 };
			Spec.Ability = (UGameplayAbility*)GA.Get()->DefaultObject;
			Spec.Level = 1;
			Spec.InputID = -1;
			Spec.SourceObject = nullptr;
			Spec.Handle.Handle = rand();
			GiveAbility(Controller->K2_GetPawn() ? ((AFortPlayerPawnAthena*)Controller->K2_GetPawn())->AbilitySystemComponent : ((AFortPlayerStateAthena*)Controller->PlayerState)->AbilitySystemComponent, &Spec.Handle, Spec);
		}
	}

	void HookAll() {
		Hooking::VFT((void**)GetVFT(UFortAbilitySystemComponentAthena::GetDefaultObj()), 245, InternalServerTryActivateAbility);
		Hooking::VFT((void**)GetVFT(UFortAbilitySystemComponent::GetDefaultObj()), 245, InternalServerTryActivateAbility);
		Hooking::VFT((void**)GetVFT(UAbilitySystemComponent::GetDefaultObj()), 245, InternalServerTryActivateAbility);
	}
}