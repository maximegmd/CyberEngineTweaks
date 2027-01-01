#include <stdafx.h>

#include "Bindings.h"
#include "../LocalizationStrings.h"

#include <CET.h>
#include <Utils.h>

#include "common/TextProcessor.h"

namespace
{
VKBind s_overlayToggleBind{
    "overlay_key", "Overlay Key", "Use this hotkey to toggle overlay on and off.",
    []
    {
        if (!CET::Get().GetBindings().IsRecordingBind())
            CET::Get().GetOverlay().Toggle();
    }};
VKBindInfo s_overlayToggleBindInfo{s_overlayToggleBind, 0, 0, false};
VKModBind s_overlayToggleModBind{"cet", s_overlayToggleBind.ID};
} // namespace

bool VKBindInfo::operator==(const std::string& id) const
{
    return Bind == id;
}

Bindings::Bindings(VKBindings& aBindings, LuaVM& aVm)
    : Widget("Bindings")
    , m_bindings(aBindings)
    , m_vm(aVm)
{
    SetLocalizedTitle("window.bindings", "Bindings");
}

WidgetResult Bindings::OnEnable()
{
    if (!m_enabled)
    {
        m_bindings.StopRecordingBind();
        RefreshLocalizedText();
        Initialize();
    }

    return Widget::OnEnable();
}

WidgetResult Bindings::OnPopup()
{
    const auto ret = UnsavedChangesPopup(
        Localization::BINDINGS_WINDOW_TITLE(), m_openChangesModal, m_madeChanges, [this] { Save(); }, [this] { ResetChanges(); });
    m_madeChanges = ret == TChangedCBResult::CHANGED;
    m_popupResult = ret;

    return m_madeChanges ? WidgetResult::ENABLED : WidgetResult::DISABLED;
}

WidgetResult Bindings::OnDisable()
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

    if (!m_enabled)
        m_bindings.StopRecordingBind();

    return m_enabled ? WidgetResult::ENABLED : WidgetResult::DISABLED;
}

void Bindings::OnUpdate()
{
    const auto frameSize = ImVec2(ImGui::GetContentRegionAvail().x, -(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.y + ImGui::GetStyle().FramePadding.y + 2.0f));
    if (ImGui::BeginChild(ImGui::GetID("Bindings"), frameSize))
    {
        m_madeChanges = false;
        for (auto modBindingsIt = m_vkBindInfos.begin(); modBindingsIt != m_vkBindInfos.end(); ++modBindingsIt)
            UpdateAndDrawModBindings(modBindingsIt.key(), modBindingsIt.value().first, modBindingsIt.value().second);
    }
    ImGui::EndChild();

    bool allHeadersExpanded = true;
    for (const auto& headerState : m_headerOpenStates)
    {
        if (!headerState.second)
        {
            allHeadersExpanded = false;
            break;
        }
    }
    m_allHeadersExpanded = allHeadersExpanded;

    // 覆盖只持续一帧，之后恢复由用户逐个点击折叠标题
    m_headerOpenOverride = -1;

    ImGui::Separator();

    const auto itemWidth = GetAlignedItemWidth(3);
    if (ImGui::Button(m_allHeadersExpanded ? Localization::BINDINGS_COLLAPSE_ALL() : Localization::BINDINGS_EXPAND_ALL(), ImVec2(itemWidth, 0)))
    {
        m_allHeadersExpanded = !m_allHeadersExpanded;
        m_headerOpenOverride = m_allHeadersExpanded ? 1 : 0;
    }
    ImGui::SameLine();
    if (ImGui::Button(Localization::BINDINGS_SAVE(), ImVec2(itemWidth, 0)))
        Save();
    ImGui::SameLine();
    if (ImGui::Button(Localization::BINDINGS_RESET_CHANGES(), ImVec2(itemWidth, 0)))
        ResetChanges();
}

void Bindings::Save()
{
    for (auto modBindingsIt = m_vkBindInfos.begin(); modBindingsIt != m_vkBindInfos.end(); ++modBindingsIt)
    {
        for (auto& binding : modBindingsIt.value().first)
        {
            if (binding.SavedCodeBind != binding.CodeBind)
                binding.SavedCodeBind = binding.CodeBind;
        }
    }

    m_bindings.Save();
}

void Bindings::ResetChanges()
{
    const bool overlayToggleChanged = s_overlayToggleBindInfo.SavedCodeBind != s_overlayToggleBindInfo.CodeBind;

    if (overlayToggleChanged && s_overlayToggleBindInfo.CodeBind != 0)
        m_bindings.UnBind(s_overlayToggleBindInfo.CodeBind);

    for (auto modBindingsIt = m_vkBindInfos.begin(); modBindingsIt != m_vkBindInfos.end(); ++modBindingsIt)
    {
        for (const auto& binding : modBindingsIt.value().first)
        {
            if (binding.CodeBind != 0 && binding.SavedCodeBind != binding.CodeBind)
                m_bindings.UnBind(binding.CodeBind);
        }
    }

    if (overlayToggleChanged && s_overlayToggleBindInfo.SavedCodeBind != 0)
    {
        m_bindings.Bind(s_overlayToggleBindInfo.SavedCodeBind, s_overlayToggleModBind);
        s_overlayToggleBindInfo.CodeBind = s_overlayToggleBindInfo.SavedCodeBind;
    }

    for (auto modBindingsIt = m_vkBindInfos.begin(); modBindingsIt != m_vkBindInfos.end(); ++modBindingsIt)
    {
        for (auto& binding : modBindingsIt.value().first)
        {
            if (binding.SavedCodeBind != 0 && binding.SavedCodeBind != binding.CodeBind)
                m_bindings.Bind(binding.SavedCodeBind, {modBindingsIt.key(), binding.Bind.ID});

            binding.CodeBind = binding.SavedCodeBind;
        }
    }
}

bool Bindings::IsFirstTimeSetup()
{
    if (s_overlayToggleBindInfo.SavedCodeBind == 0)
    {
        s_overlayToggleBindInfo.CodeBind = CET::Get().GetBindings().GetBindCodeForModBind(s_overlayToggleModBind);
        s_overlayToggleBindInfo.SavedCodeBind = s_overlayToggleBindInfo.CodeBind;
    }
    return s_overlayToggleBindInfo.SavedCodeBind == 0;
}

bool Bindings::FirstTimeSetup()
{
    RefreshLocalizedText();

    if (!IsFirstTimeSetup())
        return false;

    if (m_vkBindInfos.empty())
        Initialize();

    m_vm.BlockDraw(true);

    const auto popupTitle = std::string(Localization::BINDINGS_FIRST_TIME_SETUP_TITLE()) + "###CETFirstTimeSetup";
    ImGui::OpenPopup(popupTitle.c_str());

    if (ImGui::BeginPopupModal(popupTitle.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        const auto shorterTextSz{ImGui::CalcTextSize(Localization::BINDINGS_FIRST_TIME_SETUP_TEXT2()).x};
        const auto longerTextSz{ImGui::CalcTextSize(Localization::BINDINGS_FIRST_TIME_SETUP_TEXT1()).x};
        const auto diffTextSz{longerTextSz - shorterTextSz};

        ImGui::TextUnformatted(Localization::BINDINGS_FIRST_TIME_SETUP_TEXT1());
        ImGui::SetCursorPosX(diffTextSz / 2);
        ImGui::TextUnformatted(Localization::BINDINGS_FIRST_TIME_SETUP_TEXT2());
        ImGui::Separator();

        auto& [cetBinds, cetHotkeys] = m_vkBindInfos.at(s_overlayToggleModBind.ModName);
        UpdateAndDrawModBindings(s_overlayToggleModBind.ModName, cetBinds, cetHotkeys, true);

        auto& cetOverlayToggle = cetBinds[0];
        if (cetOverlayToggle.CodeBind != 0)
        {
            cetOverlayToggle.SavedCodeBind = cetOverlayToggle.CodeBind;
            m_bindings.Save();

            m_vm.BlockDraw(false);

            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();

            return false;
        }

        ImGui::EndPopup();
    }

    return true;
}

const VKModBind& Bindings::GetOverlayToggleModBind() noexcept
{
    return s_overlayToggleModBind;
}

const VKBind& Bindings::GetOverlayToggleBind() noexcept
{
    return s_overlayToggleBind;
}

void Bindings::RefreshLocalizedText()
{
    s_overlayToggleBind.DisplayName = Localization::BINDINGS_OVERLAY_KEY();
    s_overlayToggleBind.Description = Localization::BINDINGS_OVERLAY_KEY_DESC();
}

void Bindings::Initialize()
{
    m_headerOpenStates.clear();
    m_allHeadersExpanded = true;

    const auto& allModsBinds = m_vm.GetAllBinds();

    if (!m_vkBindInfos.empty())
    {
        assert(m_vkBindInfos.at(s_overlayToggleModBind.ModName).first.size() == 1);
        const auto& overlayToggleBindInfo = m_vkBindInfos.at(s_overlayToggleModBind.ModName).first[0];

        s_overlayToggleBindInfo.CodeBind = overlayToggleBindInfo.CodeBind;
        s_overlayToggleBindInfo.SavedCodeBind = overlayToggleBindInfo.SavedCodeBind;

        if (s_overlayToggleBindInfo.SavedCodeBind == 0)
        {
            assert(s_overlayToggleBindInfo.CodeBind);
            s_overlayToggleBindInfo.SavedCodeBind = s_overlayToggleBindInfo.CodeBind;
        }

        m_vkBindInfos.clear();
    }

    // emplace CET internal settings
    {
        auto& [vkBindInfos, hotkeyCount] = m_vkBindInfos[s_overlayToggleModBind.ModName];
        vkBindInfos.emplace_back(s_overlayToggleBindInfo);
        hotkeyCount = 1;
    }

    // emplace mod bindings
    for (const auto& modBindsIt : allModsBinds)
    {
        auto& [vkBindInfos, hotkeyCount] = m_vkBindInfos[modBindsIt.first];
        hotkeyCount = 0;
        for (const auto& vkBind : modBindsIt.second.get())
        {
            auto& vkBindInfo = vkBindInfos.emplace_back(vkBind);
            vkBindInfo.SavedCodeBind = m_bindings.GetBindCodeForModBind({modBindsIt.first, vkBind.ID});
            vkBindInfo.CodeBind = vkBindInfo.SavedCodeBind;

            if (vkBind.IsHotkey())
                ++hotkeyCount;
        }
    }

    // we have only one binding! if there are more for some reason, something didnt work as expected...
    assert(m_vkBindInfos[s_overlayToggleModBind.ModName].first.size() == 1);
}

void Bindings::UpdateAndDrawBinding(const VKModBind& acModBind, VKBindInfo& aVKBindInfo)
{
    std::string processed;

    ImGui::TableNextRow();
    ImGui::TableNextColumn();

    auto codeBind = m_bindings.GetLastRecordingResult();
    if (aVKBindInfo.IsBinding && aVKBindInfo.Bind.IsInput() && (codeBind & 0xFFFF000000000000ull) != codeBind)
    {
        m_bindings.StopRecordingBind();
        aVKBindInfo.IsBinding = false;
    }

    const auto isRecording = m_bindings.IsRecordingBind();
    if (aVKBindInfo.IsBinding && !isRecording)
    {
        const auto previousCodeBind = aVKBindInfo.CodeBind;

        if (codeBind != 0 && codeBind != previousCodeBind)
        {
            if (m_bindings.IsFirstKeyUsed(codeBind))
            {
                // note - creating copy so we are not destroying reference to modBind when we unbind
                const auto checkModBind = [this, &aVKBindInfo, codeBind](const VKModBind modBind)
                {
                    const auto cetBind = modBind == s_overlayToggleModBind;
                    if (!cetBind || aVKBindInfo.Bind.IsHotkey())
                    {
                        const auto& modName = modBind.ModName;
                        auto& [bindInfos, _] = m_vkBindInfos[modName];
                        const auto bindIt = std::find(bindInfos.begin(), bindInfos.end(), modBind.ID);
                        if (bindIt != bindInfos.cend())
                        {
                            const auto bindItCodeBindIsSame = bindIt->CodeBind == codeBind;
                            if (!cetBind || !bindItCodeBindIsSame)
                            {
                                const auto bindItCodeBind = bindIt->CodeBind;
                                if ((!cetBind && bindItCodeBindIsSame) || aVKBindInfo.Bind.IsInput() || bindIt->Bind.IsInput())
                                {
                                    m_bindings.UnBind(modBind);
                                    bindIt->CodeBind = 0;
                                }

                                if (aVKBindInfo.Bind.IsInput() && bindIt->Bind.IsHotkey() && m_bindings.IsFirstKeyUsed(codeBind))
                                {
                                    bindIt->CodeBind = bindItCodeBind;
                                    m_bindings.Bind(bindIt->CodeBind, modBind);
                                }
                                else
                                    aVKBindInfo.CodeBind = codeBind;
                            }
                        }
                    }
                };

                if (const auto* directModBind = m_bindings.GetModBindForBindCode(codeBind))
                    checkModBind(*directModBind);
                else if (const auto* indirectModBind = m_bindings.GetModBindStartingWithBindCode(codeBind))
                    checkModBind(*indirectModBind);
            }
            else
                aVKBindInfo.CodeBind = codeBind;
        }

        if (previousCodeBind != aVKBindInfo.CodeBind)
            m_bindings.Bind(aVKBindInfo.CodeBind, acModBind);

        aVKBindInfo.IsBinding = false;
    }

    bool bound = aVKBindInfo.CodeBind != 0;
    const bool unbindable = bound && acModBind != s_overlayToggleModBind;
    const bool modified = aVKBindInfo.CodeBind != aVKBindInfo.SavedCodeBind;

    ImVec4 curTextColor{ImGui::GetStyleColorVec4(ImGuiCol_Text)};
    if (!bound)
        curTextColor = ImVec4(1.0f, modified ? 0.5f : 0.0f, 0.0f, 1.0f);
    else if (modified)
        curTextColor = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);

    ImGui::PushStyleColor(ImGuiCol_Text, curTextColor);

    const auto& bind = aVKBindInfo.Bind;

    ImGui::AlignTextToFramePadding();

    const char* displayName = bind.DisplayName.c_str();
    if (TextProcessor::Process(bind.DisplayName, processed))
        displayName = processed.c_str();

    ImGui::PushID(&aVKBindInfo.Bind.ID);
    ImGui::TextUnformatted(displayName);
    ImGui::PopID();

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
    {
        if (bind.HasComplexDescription())
        {
            if (m_vm.IsInitialized())
            {
                ImGui::BeginTooltip();
                std::get<std::function<void()>>(bind.Description)();
                ImGui::EndTooltip();
            }
            else
                ImGui::SetTooltip("%s", Localization::BINDINGS_TOOLTIP_UNAVAILABLE());
        }
        if (bind.HasSimpleDescription())
        {
            const auto& description = std::get<std::string>(bind.Description);
            if (!description.empty())
            {
                const char* descText = description.c_str();
                if (TextProcessor::Process(description, processed))
                    descText = processed.c_str();
                ImGui::SetTooltip("%s", descText);
            }
        }
    }

    ImGui::TableNextColumn();

    const auto currentBindState = aVKBindInfo.IsBinding ? m_bindings.GetLastRecordingResult() : aVKBindInfo.CodeBind;
    ImGui::PushID(&aVKBindInfo.CodeBind);
    if (ImGui::Button(
            aVKBindInfo.IsBinding && currentBindState == 0 ? Localization::BINDINGS_BINDING() : VKBindings::GetBindString(currentBindState).c_str(),
            ImVec2(unbindable ? -(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.x) : -FLT_MIN, 0)))
    {
        if (!aVKBindInfo.IsBinding && !isRecording)
        {
            m_bindings.StartRecordingBind(acModBind);
            aVKBindInfo.IsBinding = true;
        }
    }
    ImGui::PopID();

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
    {
        if (bind.HasComplexDescription())
        {
            if (m_vm.IsInitialized())
            {
                ImGui::BeginTooltip();
                std::get<std::function<void()>>(bind.Description)();
                ImGui::EndTooltip();
            }
            else
                ImGui::SetTooltip("%s", Localization::BINDINGS_TOOLTIP_UNAVAILABLE());
        }
        if (bind.HasSimpleDescription())
        {
            const auto& description = std::get<std::string>(bind.Description);
            if (!description.empty())
            {
                const char* descText = description.c_str();
                if (TextProcessor::Process(description, processed))
                    descText = processed.c_str();
                ImGui::SetTooltip("%s", descText);
            }
        }
    }

    if (unbindable)
    {
        ImGui::SameLine();

        ImGui::PushID(&aVKBindInfo.SavedCodeBind);
        if (ImGui::Checkbox("##IsBound", &bound))
        {
            if (aVKBindInfo.CodeBind != 0)
            {
                m_bindings.StopRecordingBind();
                aVKBindInfo.IsBinding = false;

                m_bindings.UnBind(acModBind);
                aVKBindInfo.CodeBind = 0;
            }
        }
        ImGui::PopID();

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("%s", Localization::BINDINGS_UNBIND_TOOLTIP());
    }

    ImGui::PopStyleColor();

    m_madeChanges |= aVKBindInfo.IsBinding || aVKBindInfo.CodeBind != aVKBindInfo.SavedCodeBind;
}

void Bindings::UpdateAndDrawModBindings(const std::string& acModName, TiltedPhoques::Vector<VKBindInfo>& aVKBindInfos, size_t aHotkeyCount, bool aSimplified)
{
    if (aVKBindInfos.empty())
        return;

    auto headerOpen = aSimplified;
    if (!headerOpen)
    {
        const auto& displayName = acModName;
        std::string processed;
        const auto* headerText = displayName.c_str();
        if (TextProcessor::Process(displayName, processed))
            headerText = processed.c_str();
        const auto headerLabel = std::string(headerText) + "###CETModBind_" + acModName;
        ImGui::PushID(acModName.c_str());
        if (m_headerOpenOverride >= 0)
            ImGui::SetNextItemOpen(m_headerOpenOverride != 0, ImGuiCond_Always);
        headerOpen = ImGui::CollapsingHeader(headerLabel.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
        ImGui::PopID();
        m_headerOpenStates[acModName] = headerOpen;
    }

    if (!headerOpen)
        return;

    ImGui::TreePush((void*)nullptr);

    if (aHotkeyCount > 0)
    {
        if (!aSimplified)
        {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + GetCenteredOffsetForText(Localization::BINDINGS_HOTKEYS()));
            ImGui::TextUnformatted(Localization::BINDINGS_HOTKEYS());
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", Localization::BINDINGS_HOTKEYS_TOOLTIP());
            ImGui::Separator();
        }

        if (ImGui::BeginTable(("##HOTKEYS_" + acModName).c_str(), 2, ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchSame, ImVec2(-ImGui::GetStyle().IndentSpacing, 0)))
        {
            for (auto& binding : aVKBindInfos)
            {
                if (binding.Bind.IsHotkey())
                    UpdateAndDrawBinding({acModName, binding.Bind.ID}, binding);
            }

            ImGui::EndTable();
        }
    }

    if (aHotkeyCount < aVKBindInfos.size())
    {
        if (!aSimplified)
        {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + GetCenteredOffsetForText(Localization::BINDINGS_INPUTS()));
            ImGui::TextUnformatted(Localization::BINDINGS_INPUTS());
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", Localization::BINDINGS_INPUTS_TOOLTIP());
            ImGui::Separator();
        }

        if (ImGui::BeginTable(("##INPUTS_" + acModName).c_str(), 2, ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchSame, ImVec2(-ImGui::GetStyle().IndentSpacing, 0)))
        {
            for (auto& binding : aVKBindInfos)
            {
                if (binding.Bind.IsInput())
                    UpdateAndDrawBinding({acModName, binding.Bind.ID}, binding);
            }

            ImGui::EndTable();
        }
    }

    ImGui::TreePop();
}
