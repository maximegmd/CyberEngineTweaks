#pragma once

enum class WidgetResult
{
    DISABLED,
    ENABLED,
    CANCEL
};

struct Widget
{
    Widget(const std::string& acpName, bool aOwnerDraw = false);
    virtual ~Widget() = default;

    virtual WidgetResult OnEnable();
    virtual WidgetResult OnDisable();

    bool IsEnabled() const;
    void Toggle();

    void Draw();

    // 窗口显示名由本地化 key 动态生成；### 后的稳定 ID 不随语言变化，避免 layout.ini 累积历史窗口
    void SetLocalizedTitle(const std::string& acKey, const std::string& acStableId);

protected:
    virtual void OnUpdate() = 0;

    virtual WidgetResult OnPopup();
    virtual void OnToggle();

    std::string m_name;
    std::string m_titleKey;
    std::string m_titleId;
    bool m_ownerDraw{false};
    bool m_enabled{false};
    bool m_toggle{false};
    bool m_drawPopup{false};
};

using TWidgetCB = std::function<void()>;

enum class TChangedCBResult
{
    CHANGED,
    APPLY,
    DISCARD,
    CANCEL
};
