#pragma once

#include "Widget.h"

struct Options;

// 工具栏一级菜单“语言”对应的独立窗口。
struct LanguageSelector : Widget
{
    explicit LanguageSelector(Options& aOptions);
    ~LanguageSelector() override = default;

protected:
    void OnUpdate() override;

private:
    void ChangeLanguage(const std::string& acLanguage);

    Options& m_options;
};