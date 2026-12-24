#include <stdafx.h>

#include "Settings.h"

#include <CET.h>

#include <Utils.h>

Settings::Settings(Options& aOptions, LuaVM& aVm)
    : Widget("Settings")
    , m_options(aOptions)
    , m_vm(aVm)
{
    Load();
    m_constructed = true;
}

WidgetResult Settings::OnPopup()
{
    const auto ret = UnsavedChangesPopup("Settings", m_openChangesModal, m_madeChanges, [this] { Save(); }, [this] { Load(); });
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
        if (ImGui::CollapsingHeader("Patches", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TreePush("##PATCHES");
            if (ImGui::BeginTable("##SETTINGS_PATCHES", 2, ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchSame, ImVec2(-ImGui::GetStyle().IndentSpacing, 0)))
            {
                const auto& patchesSettings = m_options.Patches;
                UpdateAndDrawSetting(
                    "Disable Async Compute",
                    "Disables async compute, this can give a boost on older GPUs like Nvidia 10xx series for example "
                    "(requires restart to take effect).",
                    m_patches.AsyncCompute, patchesSettings.AsyncCompute);
                UpdateAndDrawSetting(
                    "Disable Anti-aliasing", "Completely disables anti-aliasing (requires restart to take effect).", m_patches.Antialiasing, patchesSettings.Antialiasing);
                UpdateAndDrawSetting(
                    "Disable Vignette", "Disables vignetting along screen borders (requires restart to take effect).", m_patches.DisableVignette, patchesSettings.DisableVignette);
                UpdateAndDrawSetting(
                    "Disable Boundary Teleport", "Allows players to access out-of-bounds locations (requires restart to take effect).", m_patches.DisableBoundaryTeleport,
                    patchesSettings.DisableBoundaryTeleport);
                UpdateAndDrawSetting(
                    "Disable V-Sync (Windows 7 only)", "Disables VSync on Windows 7 to bypass the 60 FPS limit (requires restart to take effect).", m_patches.DisableWin7Vsync,
                    patchesSettings.DisableWin7Vsync);
                
                ImGui::EndTable();
            }
            ImGui::TreePop();
        }
        if (ImGui::CollapsingHeader("Font", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TreePush("##FONT");
            if (ImGui::BeginTable("##SETTINGS_FONT", 2, ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchSame, ImVec2(-ImGui::GetStyle().IndentSpacing, 0)))
            {
                const auto& fontSettings = m_options.Font;
                UpdateAndDrawSetting(
                    "Language", "Selects the font and character set used for rendering the CET overlay. This does not translate the UI.", m_font.Language, fontSettings.Language,
                    FontSettings::GetSupportedLanguages());

                ImGui::EndTable();
            }
            ImGui::TreePop();
        }
        if (ImGui::CollapsingHeader("CET Development Settings", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TreePush("##DEV");
            if (ImGui::BeginTable("##SETTINGS_DEV", 2, ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchSame, ImVec2(-ImGui::GetStyle().IndentSpacing, 0)))
            {
                const auto& developerSettings = m_options.Developer;
                UpdateAndDrawSetting(
                    "Remove Dead Bindings",
                    "Removes all bindings which are no longer valid (disabling this could be useful when debugging mod "
                    "issues).",
                    m_developer.RemoveDeadBindings, developerSettings.RemoveDeadBindings);
                UpdateAndDrawSetting(
                    "Enable ImGui Assertions",
                    "Enables all ImGui assertions, assertions will get logged into log file of whoever triggered the "
                    "assertion (useful when debugging ImGui issues, should also be used to check mods before "
                    "shipping!).",
                    m_developer.EnableImGuiAssertions, developerSettings.EnableImGuiAssertions);
                UpdateAndDrawSetting(
                    "Dump Game Options", "Dumps all game options into main log file (requires restart to take effect).", m_developer.DumpGameOptions,
                    developerSettings.DumpGameOptions);
                UpdateAndDrawSetting(
                    "Enable JIT for Lua",
                    "Enables JIT compiler for Lua VM, which may majorly speed up the mods. Disable it in case you experience issues as a troubleshooting step (requires restart to "
                    "take effect).",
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
    if (ImGui::Button("Load", ImVec2(itemWidth, 0)))
        Load();
    ImGui::SameLine();
    if (ImGui::Button("Save", ImVec2(itemWidth, 0)))
        Save();
    ImGui::SameLine();
    if (ImGui::Button("Defaults", ImVec2(itemWidth, 0)))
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
