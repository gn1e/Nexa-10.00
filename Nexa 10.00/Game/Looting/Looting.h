#pragma once
#include "..\..\framework.h"

namespace Looting {
    FFortLootTierData* SelectLootTierData(std::vector<FFortLootTierData*> LootTierDatas) {
        float TotalWeight = 0.0f;
        for (const auto& Entry : LootTierDatas) {
            TotalWeight += Entry->Weight;
        }

        float RandomFloat = UKismetMathLibrary::RandomFloat() * TotalWeight;

        float CumulativeProbality = 0.0f;

        for (const auto& Entry : LootTierDatas) {
            CumulativeProbality += Entry->Weight;
            if (RandomFloat <= CumulativeProbality) {
                return Entry;
            }
        }

        return nullptr;
    }

    FFortLootPackageData* SelectLootPackage(std::vector<FFortLootPackageData*> LootPackages) {

        float TotalWeight = 0.0f;
        for (const auto& Entry : LootPackages) {
            TotalWeight += Entry->Weight;
        }

        float RandomFloat = UKismetMathLibrary::RandomFloat() * TotalWeight;

        float CumulativeProbality = 0.0f;

        for (const auto& Entry : LootPackages) {
            CumulativeProbality += Entry->Weight;
            if (RandomFloat <= CumulativeProbality) {
                return Entry;
            }
        }

        return nullptr;
    }

    std::vector<FFortItemEntry> GetItems(FName Name) {
        std::vector<FFortItemEntry> LootDrops;

        static UDataTable* LTD_C;
        static UDataTable* LP_C;

        LTD_C = StaticLoadObject<UDataTable>("/Game/Items/Datatables/AthenaLootTierData_Client.AthenaLootTierData_Client");
        LP_C = StaticLoadObject<UDataTable>("/Game/Items/Datatables/AthenaLootPackages_Client.AthenaLootPackages_Client");

        std::vector<FFortLootTierData*> LTD;
        std::vector<FFortLootPackageData*> LP;

        if (!LTD_C || !LP_C) return LootDrops;

        std::string LTG2S = UKismetStringLibrary::Conv_NameToString(Name).ToString();

        for (auto& Map : LTD_C->RowMap) {
            FName RowName = Map.First;
            FFortLootTierData* RowData = (FFortLootTierData*)Map.Second;
            std::string TierGroupToString = UKismetStringLibrary::Conv_NameToString(RowData->TierGroup).ToString();
            std::string LootPackageString = UKismetStringLibrary::Conv_NameToString(RowData->LootPackage).ToString();
            if (RowData->TierGroup == Name && RowData->Weight != 0) {
                LTD.push_back(RowData);
            }
        }
        FFortLootTierData* ChosenLTD = SelectLootTierData(LTD);
        if (!ChosenLTD) return LootDrops;
        std::string LPS = UKismetStringLibrary::Conv_NameToString(ChosenLTD->LootPackage).ToString();

        for (auto& Map : LP_C->RowMap) {
            FName RowName = Map.First;
            FFortLootPackageData* RowData = (FFortLootPackageData*)Map.Second;
            std::string LootPackageIDToString = UKismetStringLibrary::Conv_NameToString(RowData->LootPackageID).ToString();
            if (RowData->LootPackageID == ChosenLTD->LootPackage && RowData->Weight != 0.0) {
                LP.push_back(RowData);
            }
        }

        float LTDnum = std::floor(ChosenLTD->NumLootPackageDrops);

        for (float I = 0; I < LTDnum; I++) {
            auto LootPackage = LP.at(I);

            std::vector<FFortLootPackageData*> LootPackageCalls;

            if (LootPackage->LootPackageCall.ToString().empty()) {
                LootPackageCalls.push_back(LootPackage);
            }
            else {
                for (TPair<FName, uint8*> Map : LP_C->RowMap) {
                    FFortLootPackageData* LootPackageData = (FFortLootPackageData*)Map.Second;
                    std::string LootPackageDataString = UKismetStringLibrary::Conv_NameToString(LootPackageData->LootPackageID).ToString();
                    if (LootPackageDataString == LootPackage->LootPackageCall.ToString() && LootPackageData->Weight != 0.0) {
                        LootPackageCalls.push_back(LootPackageData);
                    }
                }
            }

            FFortLootPackageData* LootPackageCall = SelectLootPackage(LootPackageCalls);

            if (!LootPackageCall) continue;

            UFortItemDefinition* ItemDef = StaticLoadObject<UFortItemDefinition>(UKismetStringLibrary::Conv_NameToString(LootPackageCall->ItemDefinition.ObjectID.AssetPathName).
                ToString());

            if (!ItemDef) GetItems(Name);

            FFortItemEntry LootDropEntry{};
            LootDropEntry.ItemDefinition = ItemDef;
            LootDropEntry.Count = LootPackageCall->Count;

            LootDrops.push_back(LootDropEntry);
        }
        return LootDrops;
    }
}