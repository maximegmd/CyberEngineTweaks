#include <stdafx.h>

#include "CET.h"

#include "Options.h"
#include "common/ProcessExit.h"

void OptionsInitHook();
void DisableVignettePatch();
void DisableBoundaryTeleportPatch();

static HANDLE s_modInstanceMutex = nullptr;

using namespace std::chrono_literals;

static void Initialize()
{
    try
    {
        MH_Initialize();

        CET::Initialize();

        const auto& options = CET::Get().GetOptions();

        // single instance check
        s_modInstanceMutex = CreateMutex(nullptr, TRUE, TEXT("Cyber Engine Tweaks Module Instance"));
        if (s_modInstanceMutex == nullptr)
            return;

        // initialize patches

        if (options.Patches.DisableVignette)
            DisableVignettePatch();

        if (options.Patches.DisableBoundaryTeleport)
            DisableBoundaryTeleportPatch();

        OptionsInitHook();

        MH_EnableHook(nullptr);
    }
    catch (const std::exception& e)
    {
        // Remove the hooks so queued tasks cannot run on the destroyed instance.
        if (const auto logger = spdlog::get("main"))
            logger->error("Cyber Engine Tweaks failed to start: {}", e.what());
        MH_Uninitialize();
    }
    catch (...)
    {
        MH_Uninitialize();
    }
}

static void Shutdown()
{
    bool inGameProcess = false;

    if (s_modInstanceMutex)
    {
        inGameProcess = CET::Get().GetOptions().ExeValid;

        MH_DisableHook(nullptr);
        MH_Uninitialize();

        CET::Shutdown();

        ReleaseMutex(s_modInstanceMutex);
    }

    if (inGameProcess)
    {
        // flush main log (== default logger)
        spdlog::default_logger()->flush();
        spdlog::get("scripting")->flush();
    }
}

BOOL APIENTRY DllMain(HMODULE mod, DWORD ul_reason_for_call, LPVOID aReserved)
{
    // Not safe to do this, the DLL uses thread_local storage
    //DisableThreadLibraryCalls(mod);

    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH: Initialize(); break;
    case DLL_PROCESS_DETACH:
        if (ProcessExit::SelectAction(aReserved != nullptr) == ProcessExit::DetachAction::ProcessTermination)
            CET::OnProcessTermination();
        else
            Shutdown(); // Existing dynamic-unload behavior; not certified by this candidate.
        break;
    default: break;
    }

    return TRUE;
}
