#pragma once
#include "../../framework.h"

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

    UFortWorldItem* GiveItem(AFortPlayerControllerAthena* PC, UFortItemDefinition* Def, int Count = 1, int LoadedAmmo = 0, int Level = 0, bool ShowPickupNoti = true)
    {
        if (!PC || !Def) return nullptr;
        auto WorldItem = (UFortWorldItem*)Def->CreateTemporaryItemInstanceBP(Count, 0);
        WorldItem->SetOwningControllerForTemporaryItem(PC);
        WorldItem->ItemEntry.LoadedAmmo = LoadedAmmo;


        if ((Def->IsA(UFortAmmoItemDefinition::StaticClass()) ||
            Def->IsA(UFortResourceItemDefinition::StaticClass())) && ShowPickupNoti)
        {
            FFortItemEntryStateValue Value{};
            Value.IntValue = 1;
            Value.StateType = EFortItemEntryState::ShouldShowItemToast;
            WorldItem->ItemEntry.StateValues.Add(Value);
        }

        if (Def->MaxStackSize < Count)
        {
            WorldItem->ItemEntry.Count = Def->MaxStackSize;
            PC->ServerAttemptInventoryDrop(WorldItem->ItemEntry.ItemGuid, Count - Def->MaxStackSize);
        }

        auto IE = PC->WorldInventory->Inventory.ReplicatedEntries.Add(WorldItem->ItemEntry);
        auto II = PC->WorldInventory->Inventory.ItemInstances.Add(WorldItem);

        Update(PC, &WorldItem->ItemEntry);
        return WorldItem;
    }

    UFortWorldItem* GiveItem(AFortPlayerControllerAthena* PC, FFortItemEntry entry, int Count = -1, bool ShowPickupNoti = true)
    {
        if (Count == -1) Count = entry.Count;
        return GiveItem(PC, entry.ItemDefinition, Count, entry.LoadedAmmo, entry.Level, ShowPickupNoti);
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

    // todo others
}
