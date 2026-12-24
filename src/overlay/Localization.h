#pragma once

#include <string>
#include <string_view>
#include <vector>

struct Paths;

namespace Localization
{
// CET 界面语言描述。Code 使用游戏 /language 的 OnScreen 语言代码。
struct LanguageInfo
{
    const char* Code;
    const char* NativeName;
    // 语言列表标签只使用 ASCII，避免当前字体缺少阿拉伯文、韩文、泰文等字形时显示问号。
    const char* MenuName;
    const char* FontFile;
    const char* GlyphLanguage;
    bool RightToLeft;
};

// 初始化语言表，并从 config.json 读取 auto 或明确语言代码
void Initialize(const Paths& acPaths, const std::string& acSetting);

// Reload cet_languages.json while keeping the current language setting
void Reload();

// 设置 auto 或明确语言代码；返回是否成功选中已知语言
bool SetLanguage(const std::string& acSetting);

// 接收游戏设置系统直接返回的界面语言；auto 模式下变化时返回 true
bool SetGameLanguageFromGameSettings(std::string_view acCode);

[[nodiscard]] const std::string& GetSetting();
[[nodiscard]] const std::string& GetEffectiveLanguage();
[[nodiscard]] bool IsRightToLeft();
[[nodiscard]] bool IsKnownLanguage(std::string_view acCode);

[[nodiscard]] const LanguageInfo& GetLanguageInfo(std::string_view acCode);
[[nodiscard]] const std::vector<LanguageInfo>& GetLanguages();
[[nodiscard]] std::string GetLanguageDisplayName(std::string_view acCode);
[[nodiscard]] std::string GetAutoDisplayName();

// 返回当前语言文案；找不到时回退英文，再回退 key
[[nodiscard]] const char* T(std::string_view acKey);

// 处理阿拉伯语等从右向左文本；其他语言原样返回
[[nodiscard]] std::string PrepareText(std::string_view acText);
} // namespace Localization
