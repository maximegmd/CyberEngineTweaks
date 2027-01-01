#include <stdafx.h>

#include "Widget.h"

#include <CET.h>
#include "../Localization.h"

Widget::Widget(const std::string& acpName, bool aOwnerDraw)
    : m_name(acpName)
    , m_ownerDraw(aOwnerDraw)
{
}

WidgetResult Widget::OnEnable()
{
    m_enabled = true;
    return WidgetResult::ENABLED;
}

WidgetResult Widget::OnDisable()
{
    m_enabled = false;
    return WidgetResult::DISABLED;
}

bool Widget::IsEnabled() const
{
    return m_enabled;
}

void Widget::Toggle()
{
    m_toggle = true;
}

void Widget::SetLocalizedTitle(const std::string& acKey, const std::string& acStableId)
{
    m_titleKey = acKey;
    m_titleId = acStableId;
}

WidgetResult Widget::OnPopup()
{
    return m_enabled ? WidgetResult::DISABLED : WidgetResult::ENABLED;
}

void Widget::OnToggle()
{
    if (m_enabled)
    {
        const auto ret = OnDisable();
        if (ret == WidgetResult::CANCEL)
        {
            m_toggle = false;
        }
        if (ret == WidgetResult::DISABLED)
        {
            m_enabled = false;
            m_toggle = false;
        }
    }
    else
    {
        const auto ret = OnEnable();
        if (ret == WidgetResult::CANCEL)
        {
            m_toggle = false;
        }
        if (ret == WidgetResult::ENABLED)
        {
            m_enabled = true;
            m_toggle = false;
        }
    }
}

void Widget::Draw()
{
    if (m_drawPopup)
    {
        CET::Get().GetVM().BlockDraw(true);
        m_drawPopup = OnPopup() == WidgetResult::ENABLED;
        if (!m_drawPopup)
        {
            CET::Get().GetVM().BlockDraw(false);
            ImGui::CloseCurrentPopup();
        }
    }

    if (m_toggle)
        OnToggle();

    if (!m_enabled)
        return;

    bool newEnabled = m_enabled;

    if (m_ownerDraw)
        OnUpdate();
    else
    {
        const auto [width, height] = CET::Get().GetD3D12().GetResolution();
        ImGui::SetNextWindowPos(ImVec2(width * 0.2f, height * 0.2f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(width * 0.6f, height * 0.6f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSizeConstraints(ImVec2(420, 315), ImVec2(FLT_MAX, FLT_MAX));
        std::string title = m_name;
        if (!m_titleKey.empty())
        {
            title = Localization::T(m_titleKey);
            if (!m_titleId.empty())
            {
                // ### 让 ImGui 只使用稳定 ID 匹配窗口，前半段标题仍按当前语言显示。
                // 若使用 ##，本地化标题会参与 ID，切换语言就会在 layout.ini 中累积伪窗口。
                title += "###" + m_titleId;
            }
        }
        if (ImGui::Begin(title.c_str(), &newEnabled))
            OnUpdate();
        ImGui::End();
    }

    if (!newEnabled)
    {
        Toggle();
        OnToggle();
    }
}
