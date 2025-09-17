#pragma once

#include <windows.h>
#include <thread>
#include <iostream>
#include <string>
#include <fstream>
#include <mutex>
#include <vector>
#include <map>
#include <algorithm>
#include <random>
#include <unordered_set>
#include <cstdlib>
#include <ctime>   

#include "SDK/SDK.hpp"
#include "Dependencies/MinHook.h"

#include "Utilities/logger.h"
#include "Utilities/hooks.h"
using namespace SDK;

inline void* GetVFT(UObject* Object) {
	return *(void**)Object;
}

static void* (*StaticFindObjectOG)(UClass* Class, UObject* Package, const wchar_t* OrigInName, bool ExactClass) = decltype(StaticFindObjectOG)(ImageBase(0x2273b60));
static void* (*StaticLoadObjectOG)(UClass* Class, UObject* InOuter, const TCHAR* Name, const TCHAR* Filename, uint32_t LoadFlags, UObject* Sandbox, bool bAllowObjectReconciliation, void*) = decltype(StaticLoadObjectOG)(ImageBase(0x2274e40));

template<typename T>
static inline T* StaticFindObject(std::wstring ObjectName)
{
	if constexpr (std::is_same_v<T, UObject>)
	{
		return (T*)StaticFindObjectOG(nullptr, nullptr, ObjectName.c_str(), false);
	}
	else
	{
		return (T*)StaticFindObjectOG(T::StaticClass(), nullptr, ObjectName.c_str(), false);
	}
}

template<typename T = UObject>
static inline T* StaticLoadObject(const std::string& Name)
{
	auto ConvName = std::wstring(Name.begin(), Name.end());

	T* Object = StaticFindObject<T>(ConvName);

	if (!Object)
	{
		Object = (T*)StaticLoadObjectOG(T::StaticClass(), nullptr, ConvName.c_str(), nullptr, 0, nullptr, false, nullptr);
	}

	return Object;
}

template <typename T>
static inline T* Cast(UObject* Object)
{
	if (Object && Object->IsA(T::StaticClass()))
	{
		return (T*)Object;
	}

	return nullptr;
}

template<typename T>
T* GetDefaultObject()
{
	return (T*)T::StaticClass()->DefaultObject;
}

UFortKismetLibrary* GetFortKismet()
{
	return GetDefaultObject<UFortKismetLibrary>();
}

UKismetMathLibrary* GetMath()
{
	return GetDefaultObject<UKismetMathLibrary>();
}

UGameplayStatics* GetStatics()
{
	return GetDefaultObject<UGameplayStatics>();
}

template<typename T>
T* SpawnActor(UClass* Class = T::StaticClass(), FVector Loc = {}, FRotator Rot = {}, AActor* Owner = nullptr)
{
	FTransform Transform{};
	Transform.Scale3D = FVector(1, 1, 1);
	Transform.Translation = Loc;
	Transform.Rotation = FRotToQuat(Rot);

	return (T*)GetStatics()->FinishSpawningActor(
		GetStatics()->BeginDeferredActorSpawnFromClass(GetWorld(), Class, Transform, ESpawnActorCollisionHandlingMethod::AlwaysSpawn, Owner),
		Transform
	);
}

#include "Game/Abilities/Abilities.h"
#include "Game/Inventory/Inventory.h"
#include "Game/GameMode/GameMode.h"
#include "Game/Player/Controller.h"
#include "Game/Building/Farming.h"
#include "Game/Building/Building.h"
#include "Game/Building/Editing.h"

static void (*ServerReplicateActors)(void*) = decltype(ServerReplicateActors)(ImageBase(0xa0dac0));

void (*TickFlushOG)(UNetDriver* Driver);
void TickFlush(UNetDriver* Driver)
{
	if (Driver && Driver->ReplicationDriver && Driver->ClientConnections.Num() > 0) {
		ServerReplicateActors(Driver->ReplicationDriver);
	}

	return TickFlushOG(Driver);
}

enum ENetMode
{
	NM_Standalone,
	NM_DedicatedServer,
	NM_ListenServer,
	NM_Client,
	NM_MAX,
};

ENetMode GetNetMode()
{
	return ENetMode::NM_DedicatedServer;
}

void* (*DispatchRequestOG)(UObject*, __int64, __int64);
void* DispatchRequest(UMcpProfileGroup* One, __int64 Two, __int64 Three)
{
	return DispatchRequestOG(One, Two, 3);
}

namespace Misc {
	void HookAll() {
		Hooking::Hook(ImageBase(0x3441ce0), GetNetMode, nullptr);
		Hooking::Hook(ImageBase(0x315fc80), TickFlush, (void**)&TickFlushOG);
		Hooking::Hook(ImageBase(0xb7e940), DispatchRequest, (void**)&DispatchRequestOG);
		Hooking::ReturnTrue(ImageBase(0x18370a0));
		Hooking::ReturnTrue(ImageBase(0x8fb530));
		Hooking::Null(ImageBase(0x2c0cae0));
		Hooking::Null(ImageBase(0x159bf30));
		Hooking::Null(ImageBase(0x21f6900));
		Hooking::Null(ImageBase(0x1a13500));
		Hooking::Patch(ImageBase(0x344472a), 0x74);
	}
}