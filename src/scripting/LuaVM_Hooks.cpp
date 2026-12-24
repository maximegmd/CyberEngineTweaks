#include <stdafx.h>

#include "LuaVM.h"

#include <CET.h>
#include <Utils.h>

#include <reverse/RTTILocator.h>
#include <reverse/TweakDB/ResourcesList.h>

#include <RED4ext/StringView.hpp>

namespace
{

LuaVM* s_vm{nullptr};

using TOodleLZ_Decompress =
    size_t (*)(char* in, int insz, char* out, int outsz, int wantsFuzzSafety, int b, int c, void* d, void* e, void* f, void* g, void* workBuffer, size_t workBufferSize, int j);

struct Header
{
    uint32_t m_magic = 0;   // a hash of all types currently supported
    uint32_t m_version = 0; // 1
    uint32_t m_recordsCount = 0;
    uint32_t m_flatsCount = 0;
    uint32_t m_queriesCount = 0;
};

int32_t ReadCompressedInt(std::istream& aFile)
{
    int32_t uncompressed = 0;

    int8_t byte;
    aFile.read(reinterpret_cast<char*>(&byte), 1);
    uncompressed |= byte & 0x3F;
    if (byte & 0x40)
    {
        aFile.read(reinterpret_cast<char*>(&byte), 1);
        uncompressed |= (byte & 0x7F) << 6;
        if (byte & 0x80)
        {
            aFile.read(reinterpret_cast<char*>(&byte), 1);
            uncompressed |= (byte & 0x7F) << 13;
            if (byte & 0x80)
            {
                aFile.read(reinterpret_cast<char*>(&byte), 1);
                uncompressed |= (byte & 0x7F) << 20;
                if (byte & 0x80)
                {
                    aFile.read(reinterpret_cast<char*>(&byte), 1);
                    uncompressed |= byte << 27;
                }
            }
        }
    }

    return uncompressed;
}

void ReadTDBIDNameArray(std::istream& aFile, uint32_t aCount, TiltedPhoques::Map<uint64_t, TDBIDLookupEntry>& aOutMap)
{
    for (uint32_t i = 0; i < aCount; ++i)
    {
        const int32_t length = ReadCompressedInt(aFile);
        std::string str;
        str.resize(length);
        aFile.read(str.data(), length);
        aOutMap.try_emplace(TweakDBID(str).value, TDBIDLookupEntry{0, str});
    }
}

bool InitializeTweakDBMetadata(TiltedPhoques::Map<uint64_t, TDBIDLookupEntry>& lookup)
{
    auto hOodleHandle = GetModuleHandle(TEXT("oo2ext_7_win64.dll"));
    if (hOodleHandle == nullptr)
    {
        Log::Error("CDPRTweakDBMetadata::Initalize() - Could not get Oodle access");
        return false;
    }

    auto OodleLZ_Decompress = reinterpret_cast<TOodleLZ_Decompress>(GetProcAddress(hOodleHandle, "OodleLZ_Decompress"));
    if (OodleLZ_Decompress == nullptr)
    {
        Log::Error("CDPRTweakDBMetadata::Initalize() - Could not get OodleLZ_Decompress");
        return false;
    }

    const auto tdbstrPathRAW = GetAbsolutePath(L"tweakdb.str", CET::Get().GetPaths().TweakDB(), false, true);
    if (!tdbstrPathRAW.empty())
    {
        try
        {
            std::ifstream file(tdbstrPathRAW, std::ios::binary);
            file.exceptions(std::ios::badbit | std::ios::failbit | std::ios::eofbit);
            Header header;
            file.read(reinterpret_cast<char*>(&header), sizeof(Header));
            assert(header.m_version == 1);
            ReadTDBIDNameArray(file, header.m_recordsCount, lookup);
            ReadTDBIDNameArray(file, header.m_flatsCount, lookup);
            ReadTDBIDNameArray(file, header.m_queriesCount, lookup);
        }
        // this is easier for now
        catch (std::exception&)
        {
            Log::Error("CDPRTweakDBMetadata::Initalize() - Failed to load tweakdb.str!");
            return false;
        }
    }
    else
    {
        const auto tdbstrPath = GetAbsolutePath(L"tweakdbstr.kark", CET::Get().GetPaths().TweakDB(), false, true);
        if (tdbstrPath.empty())
        {
            Log::Error("CDPRTweakDBMetadata::Initalize() - Missing tweakdbstr.kark!");
            return false;
        }

        try
        {
            constexpr size_t headerSize = 8;
            auto encodedBytes = ReadWholeBinaryFile(tdbstrPath);

            std::string decodedBytes;
            decodedBytes.resize(reinterpret_cast<uint32_t*>(encodedBytes.data())[1]);

            char workingMemory[0x80000];
            auto size = OodleLZ_Decompress(
                encodedBytes.data() + headerSize, static_cast<int>(encodedBytes.size() - headerSize), decodedBytes.data(), static_cast<int>(decodedBytes.size()), 1, 1, 0, nullptr,
                nullptr, nullptr, nullptr, workingMemory, std::size(workingMemory), 3);

            assert(size == decodedBytes.size());
            if (size != decodedBytes.size())
            {
                Log::Error("CDPRTweakDBMetadata::Initalize() - Failed to decompress tweakdbstr.kark!");
                return false;
            }

            struct inline_buffer : std::streambuf
            {
                inline_buffer(char* base, std::ptrdiff_t n) { this->setg(base, base, base + n); }
            } tdbstrDecodedBuffer(decodedBytes.data(), decodedBytes.size());
            std::istream tdbstrDecodedFile(&tdbstrDecodedBuffer);
            tdbstrDecodedFile.exceptions(std::ios::badbit | std::ios::failbit | std::ios::eofbit);

            Header header;
            tdbstrDecodedFile.read(reinterpret_cast<char*>(&header), sizeof(Header));
            assert(header.m_version == 1);
            ReadTDBIDNameArray(tdbstrDecodedFile, header.m_recordsCount, lookup);
            ReadTDBIDNameArray(tdbstrDecodedFile, header.m_flatsCount, lookup);
            ReadTDBIDNameArray(tdbstrDecodedFile, header.m_queriesCount, lookup);

            Log::Info("CDPRTweakDBMetadata::Initalize() - Primary TweakDB initialization successful!");
        }
        // this is easier for now
        catch (std::exception&)
        {
            Log::Error("CDPRTweakDBMetadata::Initalize() - Failed to load tweakdbstr.kark!");
            return false;
        }
    }

    // check if we have a tweakdb that was changed by REDmod
    const auto moddedTweakDbFilePath = GetAbsolutePath(L"tweakdb.str", CET::Get().GetPaths().R6CacheModdedRoot(), false, true);
    if (moddedTweakDbFilePath.empty())
        return true;

    try
    {
        std::ifstream file(moddedTweakDbFilePath, std::ios::binary);
        file.exceptions(std::ios::badbit | std::ios::failbit | std::ios::eofbit);

        Header header;
        file.read(reinterpret_cast<char*>(&header), sizeof(Header));
        assert(header.m_version == 1);
        ReadTDBIDNameArray(file, header.m_recordsCount, lookup);
        ReadTDBIDNameArray(file, header.m_flatsCount, lookup);
        ReadTDBIDNameArray(file, header.m_queriesCount, lookup);
        Log::Info("CDPRTweakDBMetadata::Initalize() - REDMod TweakDB initialization successful!");
    }
    // this is easier for now
    // do not modify the return state since this isn't the main TweakDB
    catch (std::exception&)
    {
        Log::Warn("CDPRTweakDBMetadata::Initalize() - Failed to load REDMod TweakDB. Modded entries may not "
                  "be shown in the TweakDB Editor.");
    }

    return true;
}

} // namespace

void LuaVM::HookLog(RED4ext::IScriptable*, RED4ext::CStackFrame* apStack, void*, void*)
{
    static RTTILocator s_stringLocator("String");

    RED4ext::CString text{};

    apStack->data = nullptr;
    apStack->dataType = nullptr;

    RED4ext::ScriptRef<RED4ext::CString> ref;
    ref.innerType = s_stringLocator;
    ref.ref = &text;
    ref.hash = ref.innerType->GetName();

    apStack->currentParam++;
    const auto opcode = *apStack->code++;

    RED4ext::OpcodeHandlers::Run(opcode, apStack->context, apStack, &ref, &ref);
    apStack->code++; // skip ParamEnd

    spdlog::get("gamelog")->info("{}", ref.ref->c_str());
}

void LuaVM::HookLogChannel(RED4ext::IScriptable*, RED4ext::CStackFrame* apStack, void*, void*)
{
    static RTTILocator s_stringLocator("String");
    static RED4ext::CName s_debugChannel("DEBUG");
    static RED4ext::CName s_assertionChannel("ASSERT");

    RED4ext::CName channel;
    apStack->data = nullptr;
    apStack->dataType = nullptr;
    uint8_t opcode = *apStack->code++;
    apStack->currentParam++;

    RED4ext::OpcodeHandlers::Run(opcode, apStack->context, apStack, &channel, nullptr);

    RED4ext::CString text{};
    RED4ext::ScriptRef<RED4ext::CString> ref;
    ref.innerType = s_stringLocator;
    ref.ref = &text;
    ref.hash = ref.innerType->GetName();

    apStack->currentParam++;

    apStack->data = nullptr;
    apStack->dataType = nullptr;
    opcode = *apStack->code++;
    RED4ext::OpcodeHandlers::Run(opcode, apStack->context, apStack, &ref, &ref);

    apStack->code++; // skip ParamEnd

    if (channel == s_debugChannel)
        spdlog::get("scripting")->info("{}", ref.ref->c_str());

    std::string_view channelSV = channel.ToString();
    if (channelSV.empty())
        spdlog::get("gamelog")->info("[?{:X}] {}", channel.hash, ref.ref->c_str());
    else
    {
        if (channel == s_debugChannel)
            spdlog::get("gamelog")->debug("[{}] {}", channelSV, ref.ref->c_str());
        else if (channel == s_assertionChannel)
            spdlog::get("gamelog")->error("[{}] {}", channelSV, ref.ref->c_str());
        else
            spdlog::get("gamelog")->info("[{}] {}", channelSV, ref.ref->c_str());
    }
}

LuaVM::LuaVM(const Paths& aPaths, const Options& aOptions, VKBindings& aBindings, D3D12& aD3D12)
    : m_scripting(aPaths, aOptions, aBindings, aD3D12)
    , m_d3d12(aD3D12)
{
    Hook();

    // launch initialization of TweakDBID lookup and resource list on separate thread to not hog the game
    // resource list is currently only used by TweakDB Editor widget, it checks for initialization of this
    // before trying to access it or TweakDBID lookup
    // TweakDBID lookup is on top locked for the duration of the initialization so accessing it should not
    // be possible until it finishes

    aBindings.SetVM(this);
}

void LuaVM::Prepare()
{
    std::thread(
        [this]
        {
            {
                std::lock_guard _{m_tdbidLock};
                InitializeTweakDBMetadata(m_tdbidLookup);
            }

            ResourcesList::Get()->Initialize();
        })
        .detach();
}

TDBID* LuaVM::HookTDBIDCtorDerive(TDBID* apResult, const RED4ext::StringView* acpName, uint64_t aBase)
{
    const auto result = s_vm->m_realTDBIDCtorDerive(apResult, acpName, aBase);

    if (acpName->Data())
    {
        // Only the name hash and length of the base matter, ignore its TweakDB offset.
        constexpr uint64_t cHashAndLengthMask = 0xFF'FFFF'FFFFull;
        s_vm->RegisterTDBIDString(result->value, aBase & cHashAndLengthMask, std::string(acpName->Data(), acpName->Length()));
    }

    return result;
}

void LuaVM::HookTDBIDToStringDEBUG(RED4ext::IScriptable*, RED4ext::CStackFrame* apStack, void* apResult, void*)
{
    TDBID tdbid;
    apStack->data = nullptr;
    apStack->dataType = nullptr;
    apStack->currentParam++;
    const uint8_t opcode = *apStack->code++;
    RED4ext::OpcodeHandlers::Run(opcode, apStack->context, apStack, &tdbid, nullptr);
    apStack->code++; // skip ParamEnd

    if (apResult)
    {
        const std::string name = s_vm->GetTDBIDString(tdbid.value);
        const RED4ext::CString s(name.c_str());
        *static_cast<RED4ext::CString*>(apResult) = s;
    }
}

void LuaVM::HookTranslateBytecode(uintptr_t aBinder, uintptr_t aFunction)
{
    // Since 2.51 the game loads the bytecode one function at a time, initialize on the first function of a bind pass.
    if (!s_vm->m_scriptBindPending)
    {
        s_vm->m_scriptBindPending = true;

        // Delay our lua hook until later, to ensure that Mod Organizer's VFS is hooked up.
        CET::Get().GetVM().Initialize();
    }

    s_vm->m_realTranslateBytecode(aBinder, aFunction);
}

void LuaVM::HookRebuildRuntimeData(void* apTypeSystem)
{
    // The game rebuilds the runtime data once all the bytecode of a bind pass is loaded.
    if (s_vm->m_scriptBindPending)
    {
        s_vm->m_scriptBindPending = false;
        s_vm->PostInitializeScripting();
    }

    s_vm->m_realRebuildRuntimeData(apTypeSystem);
}

uint64_t LuaVM::HookPlayerSpawned(uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4)
{
    const auto ret = s_vm->m_realPlayerSpawned(a1, a2, a3, a4);

    if (!s_vm->m_initialized)
        s_vm->PostInitializeMods();

    return ret;
}

uint64_t LuaVM::HookTweakDBLoad(uintptr_t aThis, bool aUnk, uintptr_t aPath)
{
    const auto ret = s_vm->m_realTweakDBLoad(aThis, aUnk, aPath);

    // Disable changes tracking added to TweakDB in patch 2.0 and causing instability.
    RED4ext::TweakDB::Get()->unk160 = 0;

    s_vm->PostInitializeTweakDB();

    return ret;
}

void LuaVM::HookGameReloadFinished(uint64_t a1)
{
    s_vm->m_realGameReloadFinished(a1);
    s_vm->ReloadAllMods();
}

void LuaVM::Hook()
{
    s_vm = this;

    {
        // Natives with identical bodies are folded into one function by the linker: since 2.51 Log, LogError and LogWarning share an
        // address, and so do LogChannel and LogChannelWarning. Hook each address only once.
        struct LogHook
        {
            uint32_t Hash;
            void* pDetour;
            RED4ext::OpcodeHandlers::Handler_t* pReal;
            const char* Name;
        };

        const std::array<LogHook, 5> cLogHooks{{
            {CyberEngineTweaks::AddressHashes::CScript_Log, reinterpret_cast<void*>(&HookLog), &m_realLog, "CScript::Log"},
            {CyberEngineTweaks::AddressHashes::CScript_LogError, reinterpret_cast<void*>(&HookLog), &m_realLogError, "CScript::LogError"},
            {CyberEngineTweaks::AddressHashes::CScript_LogWarning, reinterpret_cast<void*>(&HookLog), &m_realLogWarning, "CScript::LogWarning"},
            {CyberEngineTweaks::AddressHashes::CScript_LogChannel, reinterpret_cast<void*>(&HookLogChannel), &m_realLogChannel, "CScript::LogChannel"},
            {CyberEngineTweaks::AddressHashes::CScript_LogChannelWarning, reinterpret_cast<void*>(&HookLogChannel), &m_realLogChannelWarning, "CScript::LogChannelWarning"},
        }};

        TiltedPhoques::Vector<uint8_t*> hookedLocations;
        for (const auto& [cHash, pDetour, pReal, cpName] : cLogHooks)
        {
            const RED4ext::UniversalRelocPtr<uint8_t> func(cHash);
            uint8_t* pLocation = func.GetAddr();

            if (!pLocation)
                continue;

            if (std::ranges::find(hookedLocations, pLocation) != hookedLocations.end())
            {
                Log::Info("{} function shares its address with an already hooked log function.", cpName);
                continue;
            }

            if (MH_CreateHook(pLocation, pDetour, reinterpret_cast<void**>(pReal)) != MH_OK || MH_EnableHook(pLocation) != MH_OK)
                Log::Error("Could not hook {} function!", cpName);
            else
            {
                hookedLocations.push_back(pLocation);
                Log::Info("{} function hook complete!", cpName);
            }
        }
    }

    {
        const RED4ext::UniversalRelocPtr<uint8_t> func(CyberEngineTweaks::AddressHashes::CScript_TDBIDConstructorDerive);
        uint8_t* pLocation = func.GetAddr();

        if (pLocation)
        {
            if (MH_CreateHook(pLocation, reinterpret_cast<void*>(&HookTDBIDCtorDerive), reinterpret_cast<void**>(&m_realTDBIDCtorDerive)) != MH_OK ||
                MH_EnableHook(pLocation) != MH_OK)
                Log::Error("Could not hook CScript::TDBIDConstructorDerive function!");
            else
                Log::Info("CScript::TDBIDConstructorDerive function hook complete!");
        }
    }

    {
        const RED4ext::UniversalRelocPtr<uint8_t> func(CyberEngineTweaks::AddressHashes::CScript_ToStringDEBUG);
        uint8_t* pLocation = func.GetAddr();

        if (pLocation)
        {
            if (MH_CreateHook(pLocation, reinterpret_cast<LPVOID>(HookTDBIDToStringDEBUG), reinterpret_cast<void**>(&m_realTDBIDToStringDEBUG)) != MH_OK ||
                MH_EnableHook(pLocation) != MH_OK)
                Log::Error("Could not hook CScript::ToStringDEBUG function!");
            else
            {
                Log::Info("CScript::ToStringDEBUG function hook complete!");
            }
        }
    }

    {
        const RED4ext::UniversalRelocPtr<uint8_t> func(CyberEngineTweaks::AddressHashes::CScript_TranslateBytecode);
        uint8_t* pLocation = func.GetAddr();

        if (pLocation)
        {
            if (MH_CreateHook(pLocation, reinterpret_cast<LPVOID>(HookTranslateBytecode), reinterpret_cast<void**>(&m_realTranslateBytecode)) != MH_OK ||
                MH_EnableHook(pLocation) != MH_OK)
                Log::Error("Could not hook CScript::TranslateBytecode function!");
            else
            {
                Log::Info("CScript::TranslateBytecode function hook complete!");
            }
        }
    }

    {
        const RED4ext::UniversalRelocPtr<uint8_t> func(CyberEngineTweaks::AddressHashes::CScript_RebuildRuntimeData);
        uint8_t* pLocation = func.GetAddr();

        if (pLocation)
        {
            if (MH_CreateHook(pLocation, reinterpret_cast<LPVOID>(HookRebuildRuntimeData), reinterpret_cast<void**>(&m_realRebuildRuntimeData)) != MH_OK ||
                MH_EnableHook(pLocation) != MH_OK)
                Log::Error("Could not hook CScript::RebuildRuntimeData function!");
            else
            {
                Log::Info("CScript::RebuildRuntimeData function hook complete!");
            }
        }
    }

    {
        const RED4ext::UniversalRelocPtr<uint8_t> func(CyberEngineTweaks::AddressHashes::CScript_TweakDBLoad);
        uint8_t* pLocation = func.GetAddr();

        if (pLocation)
        {
            if (MH_CreateHook(pLocation, reinterpret_cast<LPVOID>(HookTweakDBLoad), reinterpret_cast<void**>(&m_realTweakDBLoad)) != MH_OK || MH_EnableHook(pLocation) != MH_OK)
                Log::Error("Could not hook CScript::TweakDBLoad function!");
            else
            {
                Log::Info("CScript::TweakDBLoad function hook complete!");
            }
        }
    }

    {
        const RED4ext::UniversalRelocPtr<uint8_t> func(CyberEngineTweaks::AddressHashes::PlayerSystem_OnPlayerSpawned);
        uint8_t* pLocation = func.GetAddr();

        if (pLocation)
        {
            if (MH_CreateHook(pLocation, reinterpret_cast<LPVOID>(HookPlayerSpawned), reinterpret_cast<void**>(&m_realPlayerSpawned)) != MH_OK || MH_EnableHook(pLocation) != MH_OK)
                Log::Error("Could not hook PlayerSystem::OnPlayerSpawned function!");
            else
            {
                Log::Info("PlayerSystem::OnPlayerSpawned function hook complete!");
            }
        }
    }

    {
        const RED4ext::UniversalRelocPtr<uint8_t> func(CyberEngineTweaks::AddressHashes::GameServices_ReloadFinished);
        uint8_t* pLocation = func.GetAddr();

        if (pLocation)
        {
            if (MH_CreateHook(pLocation, reinterpret_cast<LPVOID>(HookGameReloadFinished), reinterpret_cast<void**>(&m_realGameReloadFinished)) != MH_OK ||
                MH_EnableHook(pLocation) != MH_OK)
                Log::Error("Could not hook GameServices::OnAdditionalContentDataReloadFinished function!");
            else
            {
                Log::Info("GameServices::OnAdditionalContentDataReloadFinished function hook complete!");
            }
        }
    }

    GameMainThread::Get().AddRunningTask(
        [this]
        {
            const auto cNow = std::chrono::high_resolution_clock::now();
            const auto cDelta = cNow - s_vm->m_lastframe;
            const auto cSeconds = std::chrono::duration_cast<std::chrono::duration<float>>(cDelta);

            s_vm->Update(cSeconds.count());

            s_vm->m_lastframe = cNow;

            return false;
        });

    GameMainThread::Get().AddShutdownTask(
        [this]
        {
            s_vm->m_scripting.UnloadAllMods();

            return true;
        });
}
