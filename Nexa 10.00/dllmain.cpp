#include "framework.h"

DWORD WINAPI MainThread(LPVOID)
{
    AllocConsole();
    FILE* File;
    freopen_s(&File, "CONOUT$", "w+", stdout);
    SetConsoleTitleA("Nexa 10.00 || Initializing...");
    StopFortniteLogs();

    if (MH_Initialize() != MH_OK) {
        UE_LOG(LogInit, Error, "MinHook initialization failed.");
        return 1;
    }
    UE_LOG(LogInit, Log, "MinHook initialized successfully.");

    Sleep(5000);

	GameMode::HookAll();
    Misc::HookAll();
	Controller::HookAll();
	Farming::HookAll();
	Building::HookAll();
	Editing::HookAll(); 
	Vehicles::HookAll();
    Creative::HookAll();
    Abilities::HookAll();

    MH_EnableHook(MH_ALL_HOOKS);

    *(bool*)(ImageBase(0x61bbd9b)) = false; // GIsClient

    UWorld::GetWorld()->OwningGameInstance->LocalPlayers.Remove(0);
    UKismetSystemLibrary::ExecuteConsoleCommand(UWorld::GetWorld(), SettingsInfo.bCreative ? L"open Creative_NoApollo_Terrain" : L"open Athena_Terrain", nullptr);
    UE_LOG(LogLevelLoad, Log, "Level has loaded!");
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        CreateThread(0, 0, MainThread, 0, 0, 0);
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }

    return TRUE;
}


