#include <stdafx.h>

#include "LanguageSelector.h"

#include "../LanguageSwitcher.h"
#include "../LocalizationStrings.h"

LanguageSelector::LanguageSelector(Options& aOptions)
    : Widget("Language")
    , m_options(aOptions)
{
    SetLocalizedTitle("window.language", "LanguageSelector");
}

void LanguageSelector::OnUpdate()
{
    const auto currentSetting = Localization::GetSetting();

    if (ImGui::BeginChild("##CETLanguageSelector", ImVec2(0, 0)))
    {
        ImGui::TextWrapped("%s", Localization::SETTINGS_LANGUAGE_TOOLTIP());
        ImGui::Separator();

        const auto autoLabel = std::string(Localization::SETTINGS_LANGUAGE_AUTO()) + " (" +
                               Localization::GetLanguageDisplayName(Localization::GetEffectiveLanguage()) + ")";
        const auto selectableSize = ImVec2(ImGui::GetContentRegionAvail().x, 0.0f);

        if (ImGui::Selectable(autoLabel.c_str(), currentSetting == "auto", ImGuiSelectableFlags_None, selectableSize))
            ChangeLanguage("auto");

        ImGui::Separator();

        for (const auto& language : Localization::GetLanguages())
        {
            const auto label = Localization::GetLanguageDisplayName(language.Code);
            ImGui::PushID(language.Code);
            if (ImGui::Selectable(label.c_str(), currentSetting == language.Code, ImGuiSelectableFlags_None, selectableSize))
                ChangeLanguage(language.Code);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", language.Code);
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

void LanguageSelector::ChangeLanguage(const std::string& acLanguage)
{
    (void)ApplyInterfaceLanguage(m_options, acLanguage);
}
