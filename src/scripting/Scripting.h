#pragma once

#include "FunctionOverride.h"
#include "ScriptStore.h"
#include "reverse/RTTIMapper.h"
#include "reverse/SingletonReference.h"

struct D3D12;

struct Scripting
{
    using LockedState = TiltedPhoques::Locked<sol::state, std::recursive_mutex>;

    Scripting(const Paths& aPaths, const Options& aOptions, VKBindings& aBindings, D3D12& aD3D12);
    ~Scripting() = default;

    void Initialize();
    void PostInitializeScripting();
    void PostInitializeTweakDB();
    void PostInitializeMods();

    [[nodiscard]] const VKBind* GetBind(const VKModBind& acModBind) const;
    [[nodiscard]] const TiltedPhoques::Vector<VKBind>* GetBinds(const std::string& acModName) const;
    [[nodiscard]] const TiltedPhoques::Map<std::string, std::reference_wrapper<const TiltedPhoques::Vector<VKBind>>>& GetAllBinds() const;

    void TriggerOnHook() const;
    void TriggerOnTweak() const;
    void TriggerOnInit() const;
    void TriggerOnUpdate(float aDeltaTime);
    void TriggerOnDraw() const;
    void TriggerOnOverlayOpen() const;
    void TriggerOnOverlayClose() const;

    sol::object GetMod(const std::string& acName) const;
    void UnloadAllMods();
    void ReloadAllMods();
    bool ExecuteLua(const std::string& acCommand) const;
    void CollectGarbage() const;

    LuaSandbox& GetSandbox();
    LockedState GetLockedState() const noexcept;
    const std::filesystem::path& GameRoot() const { return m_paths.GameRoot(); }

    static size_t Size(RED4ext::rtti::IType* apRttiType);
    static sol::object ToLua(LockedState& aState, RED4ext::CStackType& aResult);
    static RED4ext::CStackType ToRED(sol::object aObject, RED4ext::rtti::IType* apRttiType, TiltedPhoques::Allocator* apAllocator);
    static void ToRED(sol::object aObject, RED4ext::CStackType& apType);
    static void DestructRED(const RED4ext::CStackType& aStackType, bool aOwned);
    static bool IsConvertedByCopying(RED4ext::rtti::IType* aType);
    static std::shared_ptr<spdlog::logger> GetLogger(const sol::this_environment& acThisEnv);
    static std::shared_ptr<spdlog::logger> GetLogger(const sol::environment& acEnv);

protected:
    void RegisterOverrides();

    sol::object Index(const std::string& acName, sol::this_state aState, sol::this_environment aEnv);
    sol::object GetSingletonHandle(const std::string& acName, sol::this_environment aThisEnv);

private:
    TiltedPhoques::Lockable<sol::state, std::recursive_mutex> m_lua;
    TiltedPhoques::Map<std::string, sol::object> m_properties{};
    TiltedPhoques::Map<std::string, SingletonReference> m_singletons{};
    LuaSandbox m_sandbox;
    RTTIMapper m_mapper;
    ScriptStore m_store;
    FunctionOverride m_override;
    const Paths& m_paths;
    const Options& m_options;
    D3D12& m_d3d12;
};
