#pragma once

#include "Widget.h"

struct VKBindInfo
{
    const VKBind& Bind;
    uint64_t CodeBind{0};
    uint64_t SavedCodeBind{0};
    bool IsBinding{false};

    bool operator==(const std::string& id) const;
};

struct LuaVM;
struct Bindings : Widget
{
    Bindings(VKBindings& aBindings, LuaVM& aVm);
    ~Bindings() override = default;

    WidgetResult OnEnable() override;
    WidgetResult OnDisable() override;

    void Save();
    void ResetChanges();

    [[nodiscard]] static bool IsFirstTimeSetup();
    [[nodiscard]] bool FirstTimeSetup();
    static void RefreshLocalizedText();

    [[nodiscard]] static const VKModBind& GetOverlayToggleModBind() noexcept;
    [[nodiscard]] static const VKBind& GetOverlayToggleBind() noexcept;

protected:
    void OnUpdate() override;
    WidgetResult OnPopup() override;

private:
    void Initialize();
    void UpdateAndDrawBinding(const VKModBind& acModBind, VKBindInfo& aVKBindInfo);
    void UpdateAndDrawModBindings(const std::string& acModName, TiltedPhoques::Vector<VKBindInfo>& aVKBindInfos, size_t aHotkeyCount, bool aSimplified = false);

    TiltedPhoques::Map<std::string, std::pair<TiltedPhoques::Vector<VKBindInfo>, size_t>> m_vkBindInfos{};
    // 记录各模组折叠标题的展开状态，仅用于切换按钮文案；不参与绑定数据保存
    TiltedPhoques::Map<std::string, bool> m_headerOpenStates{};
    VKBindings& m_bindings;
    LuaVM& m_vm;

    TChangedCBResult m_popupResult{TChangedCBResult::APPLY};
    bool m_madeChanges{false};
    bool m_openChangesModal{true};
    bool m_allHeadersExpanded{true};
    // -1 不覆盖；0 本帧全部收起；1 本帧全部展开
    int m_headerOpenOverride{-1};
};
