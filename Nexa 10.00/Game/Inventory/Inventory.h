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

    UFortWorldItem* CreateItem(AFortPlayerController* Player, UFortItemDefinition* ItemDef, int Count = 1)
    {
        auto WorldItem = (UFortWorldItem*)ItemDef->CreateTemporaryItemInstanceBP(Count, 0);
        WorldItem->SetOwningControllerForTemporaryItem(Player);
        return WorldItem;
    }

    // todo others
}
