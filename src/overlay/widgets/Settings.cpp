#include <stdafx.h>

#include "Settings.h"
#include "../LanguageSwitcher.h"
#include "../LocalizationStrings.h"

#include <CET.h>

#include <Utils.h>

Settings::Settings(Options& aOptions, LuaVM& aVm)
    : Widget("Settings")
    , m_options(aOptions)
    , m_vm(aVm)
{
    Load();
    SetLocalizedTitle("window.settings", "Settings");
    m_constructed = true;
}

WidgetResult Settings::OnPopup()
{
    const auto ret = UnsavedChangesPopup(Localization::WINDOW_SETTINGS(), m_openChangesModal, m_madeChanges, [this] { Save(); }, [this] { Load(); });
    m_madeChanges = ret == TChangedCBResult::CHANGED;
    m_popupResult = ret;

    return m_madeChanges ? WidgetResult::ENABLED : WidgetResult::DISABLED;
}

WidgetResult Settings::OnDisable()
{
    if (m_enabled)
    {
        if (m_popupResult == TChangedCBResult::CANCEL)
        {
            m_popupResult = TChangedCBResult::APPLY;
            return WidgetResult::CANCEL;
        }

        if (m_madeChanges)
        {
            m_drawPopup = true;
            return WidgetResult::ENABLED;
        }

        m_enabled = false;
    }

    return m_enabled ? WidgetResult::ENABLED : WidgetResult::DISABLED;
}

void Settings::OnUpdate()
{
    const auto frameSize = ImVec2(ImGui::GetContentRegionAvail().x, -(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.y + ImGui::GetStyle().FramePadding.y + 2.0f));
    if (ImGui::BeginChild(ImGui::GetID("Settings"), frameSize))
    {
        m_madeChanges = false;
        if (ImGui::CollapsingHeader((std::string(Localization::SETTINGS_PATCHES()) + "###SETTINGS_PATCHES_HDR").c_str(), ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TreePush("##PATCHES");
            if (ImGui::BeginTable("##SETTINGS_PATCHES", 2, ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchSame, ImVec2(-ImGui::GetStyle().IndentSpacing, 0)))
            {
                const auto& patchesSettings = m_options.Patches;
                UpdateAndDrawSetting(
                    Localization::SETTINGS_PATCH_ASYNC_LABEL(),
                    Localization::SETTINGS_PATCH_ASYNC_TOOLTIP(),
                    m_patches.AsyncCompute, patchesSettings.AsyncCompute);
                UpdateAndDrawSetting(
                    Localization::SETTINGS_PATCH_AA_LABEL(), Localization::SETTINGS_PATCH_AA_TOOLTIP(), m_patches.Antialiasing, patchesSettings.Antialiasing);
                UpdateAndDrawSetting(
                    Localization::SETTINGS_PATCH_VIGNETTE_LABEL(), Localization::SETTINGS_PATCH_VIGNETTE_TOOLTIP(), m_patches.DisableVignette, patchesSettings.DisableVignette);
                UpdateAndDrawSetting(
                    Localization::SETTINGS_PATCH_BOUNDARY_LABEL(), Localization::SETTINGS_PATCH_BOUNDARY_TOOLTIP(), m_patches.DisableBoundaryTeleport,
                    patchesSettings.DisableBoundaryTeleport);
                UpdateAndDrawSetting(
                    Localization::SETTINGS_PATCH_VSYNC_LABEL(), Localization::SETTINGS_PATCH_VSYNC_TOOLTIP(), m_patches.DisableWin7Vsync,
                    patchesSettings.DisableWin7Vsync);
                
                ImGui::EndTable();
            }
            ImGui::TreePop();
        }
        if (ImGui::CollapsingHeader((std::string(Localization::SETTINGS_LANGUAGE_SECTION()) + "###SETTINGS_FONT_HDR").c_str(), ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TreePush("##FONT");
            if (ImGui::BeginTable("##SETTINGS_FONT", 2, ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchSame, ImVec2(-ImGui::GetStyle().IndentSpacing, 0)))
            {
                const auto currentUiLang = Localization::GetSetting();
                const auto uiPreview = currentUiLang == "auto"
                    ? (std::string(Localization::SETTINGS_LANGUAGE_AUTO()) + " (" + Localization::GetLanguageDisplayName(Localization::GetEffectiveLanguage()) + ")")
                    : Localization::GetLanguageDisplayName(currentUiLang);

                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(Localization::SETTINGS_LANGUAGE_LABEL());
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    ImGui::SetTooltip("%s", Localization::SETTINGS_LANGUAGE_TOOLTIP());
                ImGui::TableNextColumn();
                ImGui::SetNextItemWidth(-FLT_MIN);
                if (ImGui::BeginCombo("##CET_UI_LANGUAGE", uiPreview.c_str()))
                {
                    const auto autoLabel = std::string(Localization::SETTINGS_LANGUAGE_AUTO()) + " (" +
                                           Localization::GetLanguageDisplayName(Localization::GetEffectiveLanguage()) + ")";
                    if (ImGui::Selectable(autoLabel.c_str(), currentUiLang == "auto"))
                        (void)ApplyInterfaceLanguage(m_options, "auto");
                    if (currentUiLang == "auto")
                        ImGui::SetItemDefaultFocus();
                    for (const auto& language : Localization::GetLanguages())
                    {
                        const auto label = Localization::GetLanguageDisplayName(language.Code);
                        const bool isSelected = currentUiLang == language.Code;
                        ImGui::PushID(language.Code);
                        if (ImGui::Selectable(label.c_str(), isSelected))
                            (void)ApplyInterfaceLanguage(m_options, language.Code);
                        if (isSelected)
                            ImGui::SetItemDefaultFocus();
                        ImGui::PopID();
                    }
                    ImGui::EndCombo();
                }

                const auto& fontSettings = m_options.Font;
                UpdateAndDrawSetting(
                    "Font Language", "Overrides the font and character set used for rendering the CET overlay.", m_font.Language, fontSettings.Language,
                    FontSettings::GetSupportedLanguages());

                ImGui::EndTable();
            }
            ImGui::TreePop();
        }
        if (ImGui::CollapsingHeader((std::string(Localization::SETTINGS_DEVELOPER()) + "###SETTINGS_DEV_HDR").c_str(), ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TreePush("##DEV");
            if (ImGui::BeginTable("##SETTINGS_DEV", 2, ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchSame, ImVec2(-ImGui::GetStyle().IndentSpacing, 0)))
            {
                const auto& developerSettings = m_options.Developer;
                UpdateAndDrawSetting(
                    Localization::SETTINGS_DEV_REMOVE_DEAD_LABEL(),
                    Localization::SETTINGS_DEV_REMOVE_DEAD_TOOLTIP(),
                    m_developer.RemoveDeadBindings, developerSettings.RemoveDeadBindings);
                UpdateAndDrawSetting(
                    Localization::SETTINGS_DEV_ASSERTIONS_LABEL(),
                    Localization::SETTINGS_DEV_ASSERTIONS_TOOLTIP(),
                    m_developer.EnableImGuiAssertions, developerSettings.EnableImGuiAssertions);
                UpdateAndDrawSetting(
                    Localization::SETTINGS_DEV_DUMP_OPTIONS_LABEL(), Localization::SETTINGS_DEV_DUMP_OPTIONS_TOOLTIP(), m_developer.DumpGameOptions,
                    developerSettings.DumpGameOptions);
                UpdateAndDrawSetting(
                    Localization::SETTINGS_DEV_JIT_LABEL(),
                    Localization::SETTINGS_DEV_JIT_TOOLTIP(),
                    m_developer.EnableJIT, developerSettings.EnableJIT);
                UpdateAndDrawSetting(
                    "Enable Window Docking",
                    "Lets windows dock into each other and into the screen. Disable it and windows only float; every window that is docked becomes floating, and turning "
                    "it back on does not restore the old docked layout.",
                    m_developer.EnableWindowDocking, developerSettings.EnableWindowDocking);
                UpdateAndDrawSetting(
                    "Enable Screen Docking",
                    "Lets windows dock to the edges and center of the screen, which shows the screen-wide docking overlay while dragging a window. Disable it to dock "
                    "windows only into other windows; windows already docked to the screen become floating (needs Enable Window Docking).",
                    m_developer.EnableScreenDocking, developerSettings.EnableScreenDocking, !m_developer.EnableWindowDocking);
                UpdateAndDrawSetting(
                    "Dock Only While Holding Shift",
                    "Windows dock only while Shift is held during the drag, so a window never docks by accident (needs Enable Window Docking).",
                    m_developer.DockOnlyWithShift, developerSettings.DockOnlyWithShift, !m_developer.EnableWindowDocking);

                ImGui::EndTable();
            }
            ImGui::TreePop();
        }
    }
    ImGui::EndChild();

    ImGui::Separator();

    const auto itemWidth = GetAlignedItemWidth(3);
    if (ImGui::Button((std::string(Localization::SETTINGS_LOAD()) + "##SETTINGS_LOAD").c_str(), ImVec2(itemWidth, 0)))
        Load();
    ImGui::SameLine();
    if (ImGui::Button((std::string(Localization::SETTINGS_SAVE()) + "##SETTINGS_SAVE").c_str(), ImVec2(itemWidth, 0)))
        Save();
    ImGui::SameLine();
    if (ImGui::Button((std::string(Localization::SETTINGS_DEFAULTS()) + "##SETTINGS_DEFAULTS").c_str(), ImVec2(itemWidth, 0)))
        ResetToDefaults();
}

void Settings::Load()
{
    const auto previousFont = m_options.Font;

    m_options.Load();

    m_patches = m_options.Patches;
    m_font = m_options.Font;
    m_developer = m_options.Developer;

    if (m_constructed && m_options.Font != previousFont && CET::Get().GetD3D12().IsInitialized())
        CET::Get().GetD3D12().RequestFontReload();
}

void Settings::Save() const
{
    const bool fontChanged = m_options.Font != m_font;

    m_options.Patches = m_patches;
    m_options.Font = m_font;
    m_options.Developer = m_developer;

    m_options.Save();

    if (fontChanged)
        CET::Get().GetD3D12().RequestFontReload();
}

void Settings::ResetToDefaults()
{
    const auto previousFont = m_options.Font;

    m_options.ResetToDefaults();

    m_patches = m_options.Patches;
    m_font = m_options.Font;
    m_developer = m_options.Developer;

    if (m_options.Font != previousFont)
        CET::Get().GetD3D12().RequestFontReload();
}

namespace
{
template <typename TDrawControl> bool DrawSettingRow(const std::string& acLabel, const std::string& acTooltip, const bool acModified, TDrawControl&& aDrawControl)
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();

    ImVec4 curTextColor = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    if (acModified)
        curTextColor = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);

    ImGui::AlignTextToFramePadding();

    ImGui::PushStyleColor(ImGuiCol_Text, curTextColor);

    ImGui::PushID(&acLabel);
    ImGui::TextUnformatted(acLabel.c_str());
    ImGui::PopID();

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && !acTooltip.empty())
        ImGui::SetTooltip("%s", acTooltip.c_str());

    ImGui::TableNextColumn();

    aDrawControl();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && !acTooltip.empty())
        ImGui::SetTooltip("%s", acTooltip.c_str());

    ImGui::PopStyleColor();

    return acModified;
}
} // namespace

void Settings::UpdateAndDrawSetting(const std::string& acLabel, const std::string& acTooltip, bool& aCurrent, const bool& acSaved, const bool aDisabled)
{
    ImGui::BeginDisabled(aDisabled);

    const bool modified = aCurrent != acSaved;
    m_madeChanges |= DrawSettingRow(
        acLabel, acTooltip, modified,
        [&]
        {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - ImGui::GetFrameHeight()) / 2);
            ImGui::Checkbox(("##" + acLabel).c_str(), &aCurrent);
        });

    ImGui::EndDisabled();
}

void Settings::UpdateAndDrawSetting(
    const std::string& acLabel, const std::string& acTooltip, std::string& aCurrent, const std::string& acSaved, std::span<const FontLanguageInfo> acOptions)
{
    const bool modified = aCurrent != acSaved;
    const auto* pSelected = FontSettings::FindLanguage(aCurrent);
    const std::string preview = pSelected ? std::string(pSelected->Label) : aCurrent;

    m_madeChanges |= DrawSettingRow(
        acLabel, acTooltip, modified,
        [&]
        {
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (ImGui::BeginCombo(("##" + acLabel).c_str(), preview.c_str()))
            {
                for (const auto& option : acOptions)
                {
                    const bool isSelected = aCurrent == option.Key;
                    if (ImGui::Selectable(option.Label.data(), isSelected))
                        aCurrent = option.Key;
                    if (isSelected)
                        ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
        });
}
