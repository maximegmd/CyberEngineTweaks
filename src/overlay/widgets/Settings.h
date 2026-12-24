#pragma once

#include "Widget.h"

#include <Options.h>
#include <span>

struct LuaVM;
struct Settings : Widget
{
    Settings(Options& aOptions, LuaVM& aVm);
    ~Settings() override = default;

    WidgetResult OnDisable() override;

    void Load();
    void Save() const;
    void ResetToDefaults();

protected:
    void OnUpdate() override;
    WidgetResult OnPopup() override;

private:
    void UpdateAndDrawSetting(const std::string& acLabel, const std::string& acTooltip, bool& aCurrent, const bool& acSaved, bool aDisabled = false);
    void
    UpdateAndDrawSetting(const std::string& acLabel, const std::string& acTooltip, std::string& aCurrent, const std::string& acSaved, std::span<const FontLanguageInfo> acOptions);

    PatchesSettings m_patches;
    FontSettings m_font;
    DeveloperSettings m_developer;

    Options& m_options;
    LuaVM& m_vm;

    TChangedCBResult m_popupResult{TChangedCBResult::APPLY};
    bool m_madeChanges{false};
    bool m_openChangesModal{true};
    bool m_constructed{false};
};
