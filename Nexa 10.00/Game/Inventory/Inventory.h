#pragma once
#include "../../framework.h"

static inline bool AreGuidsEqual(const SDK::FGuid& L, const SDK::FGuid& R)
{
    return L.A == R.A && L.B == R.B && L.C == R.C && L.D == R.D;
}

namespace Inventory
{
    void Update(AFortPlayerController* Player, FFortItemEntry* Entry = nullptr)
    {
        Player->WorldInventory->bRequiresLocalUpdate = true;
        Player->WorldInventory->HandleInventoryLocalUpdate();

        if (Entry)
        {
            Player->WorldInventory->Inventory.MarkItemDirty(*Entry);
        }
        else
        {
            Player->WorldInventory->Inventory.MarkArrayDirty();
        }
    }

    bool IsPrimaryQuickbar(UFortItemDefinition* Def)
    {
        return !Def->IsA(UFortWeaponMeleeItemDefinition::StaticClass()) &&
            !Def->IsA(UFortResourceItemDefinition::StaticClass()) &&
            !Def->IsA(UFortAmmoItemDefinition::StaticClass()) &&
            !Def->IsA(UFortTrapItemDefinition::StaticClass()) &&
            !Def->IsA(UFortBuildingItemDefinition::StaticClass()) &&
            !Def->IsA(UFortEditToolItemDefinition::StaticClass());
    }

    FFortItemEntry* FindItemEntry(AFortPlayerController* PC, UFortItemDefinition* ItemDef)
    {
        if (!PC || !PC->WorldInventory)
            return nullptr;
        for (int i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); ++i)
        {
            if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition == ItemDef)
            {
                return &PC->WorldInventory->Inventory.ReplicatedEntries[i];
            }
        }
        return nullptr;
    }

    UFortWorldItem* GiveItem(AFortPlayerControllerAthena* PC, UFortItemDefinition* Def, int Count = 1, int LoadedAmmo = 0, int Level = 0, bool ShowPickupNoti = true, bool bForceCreation = false)
    {
        if (!PC || !Def || Count <= 0 || !PC->WorldInventory)
            return nullptr;

        auto CreateAndAddInstance = [&](int instanceCount) -> UFortWorldItem*
            {
                auto WorldItem = static_cast<UFortWorldItem*>(Def->CreateTemporaryItemInstanceBP(instanceCount, Level));
                if (!WorldItem) return nullptr;

                WorldItem->SetOwningControllerForTemporaryItem(PC);
                WorldItem->ItemEntry.LoadedAmmo = LoadedAmmo;

                if ((Def->IsA(UFortAmmoItemDefinition::StaticClass()) ||
                    Def->IsA(UFortResourceItemDefinition::StaticClass())) &&
                    ShowPickupNoti)
                {
                    FFortItemEntryStateValue Value{};
                    Value.IntValue = 1;
                    Value.StateType = EFortItemEntryState::ShouldShowItemToast;
                    WorldItem->ItemEntry.StateValues.Add(Value);
                }

                if (Def->MaxStackSize < instanceCount)
                {
                    WorldItem->ItemEntry.Count = Def->MaxStackSize;
                    PC->ServerAttemptInventoryDrop(WorldItem->ItemEntry.ItemGuid, instanceCount - Def->MaxStackSize);
                }

                PC->WorldInventory->Inventory.ReplicatedEntries.Add(WorldItem->ItemEntry);
                PC->WorldInventory->Inventory.ItemInstances.Add(WorldItem);

                Update(PC, &WorldItem->ItemEntry);
                return WorldItem;
            };

        auto CreateMultipleInstances = [&](int count) -> UFortWorldItem*
            {
                UFortWorldItem* FirstCreated = nullptr;
                for (int i = 0; i < count; ++i)
                {
                    UFortWorldItem* Created = CreateAndAddInstance(1);
                    if (!FirstCreated) FirstCreated = Created;
                }
                return FirstCreated;
            };

        if (!bForceCreation)
        {
            if (auto ExistingEntry = FindItemEntry(PC, Def))
            {
                if (Def->MaxStackSize <= 1)
                    return CreateMultipleInstances(Count);

                int NewCount = ExistingEntry->Count + Count;
                if (NewCount > Def->MaxStackSize)
                {
                    int overflow = NewCount - Def->MaxStackSize;
                    ExistingEntry->Count = Def->MaxStackSize;
                    PC->ServerAttemptInventoryDrop(ExistingEntry->ItemGuid, overflow);
                }
                else
                {
                    ExistingEntry->Count = NewCount;
                }

                Update(PC, ExistingEntry);

                for (UFortWorldItem* Inst : PC->WorldInventory->Inventory.ItemInstances)
                {
                    if (Inst && AreGuidsEqual(Inst->ItemEntry.ItemGuid, ExistingEntry->ItemGuid))
                        return Inst;
                }
                return nullptr;
            }
        }

        return (Def->MaxStackSize <= 1) ? CreateMultipleInstances(Count) : CreateAndAddInstance(Count);
    }


    UFortWorldItem* GiveItem(AFortPlayerControllerAthena* PC, FFortItemEntry entry, int Count = -1, bool ShowPickupNoti = true)
    {
        if (Count == -1) Count = entry.Count;
        return GiveItem(PC, entry.ItemDefinition, Count, entry.LoadedAmmo, entry.Level, ShowPickupNoti);
    }

    static int GetClipSize(UFortWeaponItemDefinition* WeaponDef, UFortItemDefinition* ItemDef)
    {
        if (!ItemDef)
        {
            return 0;
        }

        if (auto RangedDef = Cast<UFortWeaponRangedItemDefinition>(ItemDef))
        {
            if (auto DataTable = RangedDef->WeaponStatHandle.DataTable)
            {
                auto& RowMap = *(UE::TMap<FName, FFortRangedWeaponStats*>*)(__int64(DataTable) + 0x30);
                auto& Elements = RowMap.Pairs.Elements.Data;

                for (int i = 0; i < Elements.Num(); ++i)
                {
                    auto& Element = Elements[i].ElementData.Value;

                    if (!Element.Second) continue;

                    if (Element.First == RangedDef->WeaponStatHandle.RowName)
                    {
                        return Element.Second->ClipSize;
                    }
                }
            }
        }
        return 0;
    }


AFortPickupAthena* SpawnPickup(FVector Loc, UFortItemDefinition* Def, int Count, int LoadedAmmo, EFortPickupSourceTypeFlag SourceTypeFlag = EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource SpawnSource = EFortPickupSpawnSource::Unset, AFortPlayerPawn* Pawn = nullptr, bool Toss = true)
{
	auto MechWeapon = StaticLoadObject<UFortWeaponRangedItemDefinition>("/Game/Athena/Items/Weapons/Vehicles/WID_OstrichShotgunTest2.WID_OstrichShotgunTest2");
	if (Def == MechWeapon) return nullptr;

	AFortPickupAthena* NewPickup = SpawnActor<AFortPickupAthena>(AFortPickupAthena::StaticClass(), Loc);
	NewPickup->bRandomRotation = true;
	NewPickup->PrimaryPickupItemEntry.ItemDefinition = Def;
	NewPickup->PrimaryPickupItemEntry.Count = Count;
	NewPickup->PrimaryPickupItemEntry.LoadedAmmo = LoadedAmmo;
	NewPickup->OnRep_PrimaryPickupItemEntry();
	NewPickup->PawnWhoDroppedPickup = Pawn;

	NewPickup->TossPickup(Loc, Pawn, -1, Toss, SourceTypeFlag, SpawnSource);
	NewPickup->bTossedFromContainer = SpawnSource == EFortPickupSpawnSource::Chest || SpawnSource == EFortPickupSpawnSource::AmmoBox;
	if (NewPickup->bTossedFromContainer) NewPickup->OnRep_TossedFromContainer();

	return NewPickup;
}

AFortPickupAthena* SpawnPickup(FVector Loc, FFortItemEntry& Entry, EFortPickupSourceTypeFlag SourceTypeFlag = EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource SpawnSource = EFortPickupSpawnSource::Unset, AFortPlayerPawn* Pawn = nullptr, int OverrideCount = -1, bool Toss = true)
{
	auto MechWeapon = StaticLoadObject<UFortWeaponRangedItemDefinition>("/Game/Athena/Items/Weapons/Vehicles/WID_OstrichShotgunTest2.WID_OstrichShotgunTest2");
	if (Entry.ItemDefinition == MechWeapon) return nullptr;

	AFortPickupAthena* NewPickup = SpawnActor<AFortPickupAthena>(AFortPickupAthena::StaticClass(), Loc);
	NewPickup->bRandomRotation = true;
	NewPickup->PrimaryPickupItemEntry = Entry;
	NewPickup->PrimaryPickupItemEntry.Count = OverrideCount != -1 ? OverrideCount : Entry.Count;
	NewPickup->OnRep_PrimaryPickupItemEntry();
	NewPickup->PawnWhoDroppedPickup = Pawn;

	NewPickup->TossPickup(Loc, Pawn, -1, Toss, SourceTypeFlag, SpawnSource);
	NewPickup->bTossedFromContainer = SpawnSource == EFortPickupSpawnSource::Chest || SpawnSource == EFortPickupSpawnSource::AmmoBox;
	if (NewPickup->bTossedFromContainer) NewPickup->OnRep_TossedFromContainer();

	return NewPickup;
}
}
