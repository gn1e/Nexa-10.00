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


	void HookAll() {
		Hooking::VFT((void**)GetVFT(UFortAbilitySystemComponentAthena::GetDefaultObj()), 245, InternalServerTryActivateAbility);
		Hooking::VFT((void**)GetVFT(UFortAbilitySystemComponent::GetDefaultObj()), 245, InternalServerTryActivateAbility);
		Hooking::VFT((void**)GetVFT(UAbilitySystemComponent::GetDefaultObj()), 245, InternalServerTryActivateAbility);
	}
}