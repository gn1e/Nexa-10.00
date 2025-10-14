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
#include "Utilities/globals.h"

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

void sinCos(float* ScalarSin, float* ScalarCos, float Value)
{
	float quotient = (0.31830988618f * 0.5f) * Value;
	if (Value >= 0.0f)
	{
		quotient = (float)((int)(quotient + 0.5f));
	}
	else
	{
		quotient = (float)((int)(quotient - 0.5f));
	}
	float y = Value - (2.0f * 3.1415926535897932f) * quotient;
	float sign;
	if (y > 1.57079632679f)
	{
		y = 3.1415926535897932f - y;
		sign = -1.0f;
	}
	else if (y < -1.57079632679f)
	{
		y = -3.1415926535897932f - y;
		sign = -1.0f;
	}
	else
	{
		sign = +1.0f;
	}
	float y2 = y * y;
	*ScalarSin = (((((-2.3889859e-08f * y2 + 2.7525562e-06f) * y2 - 0.00019840874f) * y2 + 0.0083333310f) * y2 - 0.16666667f) * y2 + 1.0f) * y;
	float p = ((((-2.6051615e-07f * y2 + 2.4760495e-05f) * y2 - 0.0013888378f) * y2 + 0.041666638f) * y2 - 0.5f) * y2 + 1.0f;
	*ScalarCos = sign * p;
}

namespace UE
{
	template <int32_t NumElements>
	struct TInlineAllocator
	{
		template <int32_t Size, int32_t Alignment>
		struct alignas(Alignment) TAlligendBytes
		{
			uint8_t Pad[Size];
		};

		template <typename ElementType>
		struct TTypeCompatibleBytes : public TAlligendBytes<sizeof(ElementType), alignof(ElementType)>
		{
		};

		template <typename ElementType>
		class ForElementType
		{
			friend class TBitArray;

		private:
			TTypeCompatibleBytes<ElementType> InlineData[NumElements];
			ElementType* SecondaryData;
		};
	};;

	class TBitArray
	{
	private:
		TInlineAllocator<4>::ForElementType<uint32_t> Data;
		int32_t NumBits;
		int32_t MaxBits;
	};

	template <typename ElementType>
	union TSparseArrayElementOrListLink
	{
		TSparseArrayElementOrListLink(ElementType& InElement)
			: ElementData(InElement)
		{
		}
		TSparseArrayElementOrListLink(ElementType&& InElement)
			: ElementData(InElement)
		{
		}

		TSparseArrayElementOrListLink(int32_t InPrevFree, int32_t InNextFree)
			: PrevFreeIndex(InPrevFree)
			, NextFreeIndex(InNextFree)
		{
		}

		TSparseArrayElementOrListLink<ElementType> operator=(const TSparseArrayElementOrListLink<ElementType>& Other)
		{
			return TSparseArrayElementOrListLink(Other.NextFreeIndex, Other.PrevFreeIndex);
		}

		ElementType ElementData;
		int32_t PrevFreeIndex;
		int32_t NextFreeIndex;
	};

	template<typename InElementType>
	class TSparseArray
	{
	public:
		typedef TSparseArrayElementOrListLink<InElementType> FSparseArrayElement;

		TArray<FSparseArrayElement> Data;
		TBitArray AllocationFlags;
		int32_t FirstFreeIndex;
		int32_t NumFreeIndices;

	};

	class FSetElementId
	{
		int32_t Index;
	};

	template<typename InElementType>
	class TSetElementBase
	{
	public:
		typedef InElementType ElementType;
		ElementType Value;
		FSetElementId HashNextId;
		int32_t HashIndex;
	};

	template <typename InElementType>
	class TSetElement : public TSetElementBase<InElementType>
	{

	};

	template<typename InElementType>
	class TSet
	{
	public:
		typedef TSetElement<InElementType> SetElementType;
		typedef TSparseArray<SetElementType>     ElementArrayType;
		ElementArrayType Elements;
		int32_t Hash;
		mutable int32_t	 HashSize;

	};

	template<typename KeyType, typename ValueType>
	struct TMap
	{
		typedef TPair<KeyType, ValueType> ElementType;
		TSet<ElementType> Pairs;
	};
}

class FOutputDevice
{
public:
	bool bSuppressEventTag;
	bool bAutoEmitLineTerminator;
};

class FFrame : public FOutputDevice
{
public:
	void** VTable;
	UFunction* Node;
	UObject* Object;
	uint8* Code;
	uint8* Locals;
	void* MostRecentProperty;
	uint8_t* MostRecentPropertyAddress;
	UField* PropertyChainForCompiledIn;

public:
	inline void StepCompiledIn(void* const Result, bool ForceExplicitProp = false)
	{
		if (Code && !ForceExplicitProp)
		{
			((void (*)(FFrame*, UObject*, void* const))(ImageBase(0x22754d0)))(this, Object, Result);
		}
		else
		{
			UField* _Prop = PropertyChainForCompiledIn;
			PropertyChainForCompiledIn = _Prop->Next;
			((void (*)(FFrame*, void* const, UField*))(ImageBase(0x2275500)))(this, Result, _Prop);
		}
	}

	template <typename T>
	inline T& StepCompiledInRef() {
		T TempVal{};
		MostRecentPropertyAddress = nullptr;

		if (Code)
		{
			((void (*)(FFrame*, UObject*, void* const))(ImageBase(0x22754d0)))(this, Object, &TempVal);
		}
		else
		{
			UField* _Prop = PropertyChainForCompiledIn;
			PropertyChainForCompiledIn = _Prop->Next;
			((void (*)(FFrame*, void* const, UField*))(ImageBase(0x2275500)))(this, &TempVal, _Prop);
		}

		return MostRecentPropertyAddress ? *(T*)MostRecentPropertyAddress : TempVal;
	}

	inline void IncrementCode()
	{
		Code = (uint8_t*)(__int64(Code) + (bool)Code);
	}
};

FQuat FRotToQuat(FRotator Rot)
{
	const float DEG_TO_RAD = 3.1415926535897932f / (180.f);
	const float DIVIDE_BY_2 = DEG_TO_RAD / 2.f;
	float SP, SY, SR;
	float CP, CY, CR;

	sinCos(&SP, &CP, Rot.Pitch * DIVIDE_BY_2);
	sinCos(&SY, &CY, Rot.Yaw * DIVIDE_BY_2);
	sinCos(&SR, &CR, Rot.Roll * DIVIDE_BY_2);

	FQuat RotationQuat;
	RotationQuat.X = CR * SP * SY - SR * CP * CY;
	RotationQuat.Y = -CR * SP * CY - SR * CP * SY;
	RotationQuat.Z = CR * CP * SY - SR * SP * CY;
	RotationQuat.W = CR * CP * CY + SR * SP * SY;

	return RotationQuat;
}

template<typename T>
T* SpawnActor(UClass* Class = T::StaticClass(), FVector Loc = {}, FRotator Rot = {}, AActor* Owner = nullptr)
{
	FTransform Transform{};
	Transform.Scale3D = FVector(1, 1, 1);
	Transform.Translation = Loc;
	Transform.Rotation = FRotToQuat(Rot);

	return (T*)GetStatics()->FinishSpawningActor(
		GetStatics()->BeginDeferredActorSpawnFromClass(UWorld::GetWorld(), Class, Transform, ESpawnActorCollisionHandlingMethod::AlwaysSpawn, Owner),
		Transform
	);
}

#include "Game/Looting/Looting.h"
#include "Game/Abilities/Abilities.h"
#include "Game/Inventory/Inventory.h"
#include "Game/GameMode/GameMode.h"
#include "Game/ZoneWars/ZoneWars.h"
#include "Game/Player/Controller.h"
#include "Game/Building/Farming.h"
#include "Game/Building/Building.h"
#include "Game/Building/Editing.h"
#include "Game/Vehicles/Vehicles.h"
#include "Game/Creative/Creative.h"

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

float GetMaxTickRate(UEngine* Engine, float DeltaTime, bool bAllowFrameRateSmoothing) {
	return 67.f;
}

namespace Misc {
	void HookAll() {
		Hooking::Hook(ImageBase(0x3441ce0), GetNetMode, nullptr);
		Hooking::Hook(ImageBase(0x33f2e60), GetMaxTickRate, nullptr);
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