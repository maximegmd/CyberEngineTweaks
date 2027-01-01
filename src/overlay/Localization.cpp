#include <stdafx.h>

#include "Localization.h"

#include <CET.h>
#include <Utils.h>

#include <cctype>
#include <string>
#include <unordered_map>
#include <utility>

namespace
{
using TranslationMap = std::unordered_map<std::string, std::string>;

// 游戏本体提供的全部文本语言。Code 与 /language 的 OnScreen 值一致。
const std::vector<Localization::LanguageInfo> s_languages = {
    {"zh-cn", "简体中文", "Chinese (Simplified)", "NotoSansSC-Regular.otf", "ChineseSimplified", false},
    {"zh-tw", "繁體中文", "Chinese (Traditional)", "NotoSansTC-Regular.otf", "ChineseTraditional", false},
    {"en", "English", "English", "NotoSans-Regular.ttf", "Latin", false},
    {"ar", "العربية", "Arabic", "NotoSansArabic-Regular.ttf", "Arabic", true},
    {"cs", "Čeština", "Czech", "NotoSans-Regular.ttf", "Latin", false},
    {"de", "Deutsch", "German", "NotoSans-Regular.ttf", "Latin", false},
    {"es-es", "Español (España)", "Spanish (Spain)", "NotoSans-Regular.ttf", "Latin", false},
    {"es-mx", "Español (Latinoamérica)", "Spanish (Latin America)", "NotoSans-Regular.ttf", "Latin", false},
    {"fr", "Français", "French", "NotoSans-Regular.ttf", "Latin", false},
    {"hu", "Magyar", "Hungarian", "NotoSans-Regular.ttf", "Latin", false},
    {"it", "Italiano", "Italian", "NotoSans-Regular.ttf", "Latin", false},
    {"ja", "日本語", "Japanese", "NotoSansJP-Regular.otf", "Japanese", false},
    {"ko", "한국어", "Korean", "NotoSansKR-Regular.otf", "Korean", false},
    {"pl", "Polski", "Polish", "NotoSans-Regular.ttf", "Latin", false},
    {"pt", "Português (Brasil)", "Portuguese (Brazil)", "NotoSans-Regular.ttf", "Latin", false},
    {"ru", "Русский", "Russian", "NotoSans-Regular.ttf", "Cyrillic", false},
    {"th", "ไทย", "Thai", "NotoSansThai-Regular.ttf", "Thai", false},
    {"tr", "Türkçe", "Turkish", "NotoSans-Regular.ttf", "Latin", false},
    {"ua", "Українська", "Ukrainian", "NotoSans-Regular.ttf", "Cyrillic", false},
};

std::filesystem::path s_cetRoot;
std::unordered_map<std::string, TranslationMap> s_allTranslations;
TranslationMap s_activeTranslations;
TranslationMap s_englishTranslations;
std::string s_setting{"auto"};
std::string s_effective{"en"};
std::string s_gameLanguage{"en"};

[[nodiscard]] std::string ToLower(std::string acValue)
{
    std::ranges::transform(acValue, acValue.begin(), [](const unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return acValue;
}

// 把游戏和 Windows 常见的语言写法统一为 s_languages 中的代码
[[nodiscard]] std::string NormalizeLanguageCode(std::string_view acValue)
{
    auto code = ToLower(std::string(acValue));
    trim(code);
    std::ranges::replace(code, '_', '-');

    if (code.empty())
        return {};
    if (code == "zh" || code.starts_with("zh-"))
    {
        if (code.find("tw") != std::string::npos || code.find("hk") != std::string::npos || code.find("mo") != std::string::npos)
            return "zh-tw";
        return "zh-cn";
    }
    if (code == "es" || code == "es-es")
        return "es-es";
    if (code.find("es-mx") == 0 || code.find("es-419") == 0)
        return "es-mx";
    if (code.find("pt") == 0)
        return "pt";
    if (code == "uk" || code == "uk-ua" || code == "ua")
        return "ua";
    if (code.find("en") == 0)
        return "en";

    for (const auto& language : s_languages)
    {
        if (code == language.Code)
            return language.Code;
    }
    return {};
}

[[nodiscard]] const Localization::LanguageInfo& FindLanguage(std::string_view acCode)
{
    const auto normalized = NormalizeLanguageCode(acCode);
    for (const auto& language : s_languages)
    {
        if (normalized == language.Code)
            return language;
    }

    // 未知语言统一回退英文；语言顺序调整后不能再依赖固定下标。
    for (const auto& language : s_languages)
    {
        if (std::string_view(language.Code) == "en")
            return language;
    }
    return s_languages.front();
}

[[nodiscard]] std::filesystem::path GetLocalAppDataPath()
{
    std::wstring buffer(32768, L'\0');
    const auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size())
        return {};
    buffer.resize(length);
    return std::filesystem::path(buffer);
}

// 读取游戏设置中真正生效的界面语言；等价于 Lua 的 GetVar("/language", "OnScreen")
[[nodiscard]] std::string DetectGameLanguageFromUserSettings()
{
    const auto path = GetLocalAppDataPath() / L"CD Projekt Red" / L"Cyberpunk 2077" / L"UserSettings.json";
    std::ifstream input(path);
    if (!input)
        return {};

    auto config = nlohmann::json::parse(input, nullptr, false);
    if (config.is_discarded() || !config.contains("data") || !config["data"].is_array())
        return {};

    for (const auto& group : config["data"])
    {
        if (!group.is_object() || group.value("group_name", std::string{}) != "/language" || !group.contains("options") || !group["options"].is_array())
            continue;

        std::string fallback;
        for (const auto& option : group["options"])
        {
            if (!option.is_object() || !option.contains("value") || !option["value"].is_string())
                continue;

            const auto value = NormalizeLanguageCode(option["value"].get<std::string>());
            if (option.value("name", std::string{}) == "OnScreen")
                return value;
            if (option.value("name", std::string{}) == "Platform" && fallback.empty())
                fallback = value;
        }
        if (!fallback.empty())
            return fallback;
    }
    return {};
}

[[nodiscard]] std::string DetectWindowsLanguage()
{
    const auto langId = GetUserDefaultUILanguage();
    switch (PRIMARYLANGID(langId))
    {
    case LANG_ARABIC:
        return "ar";
    case LANG_CZECH:
        return "cs";
    case LANG_GERMAN:
        return "de";
    case LANG_ENGLISH:
        return "en";
    case LANG_SPANISH:
        if (SUBLANGID(langId) == SUBLANG_SPANISH_MEXICAN || SUBLANGID(langId) == SUBLANG_SPANISH_MODERN)
            return "es-mx";
        return "es-es";
    case LANG_FRENCH:
        return "fr";
    case LANG_HUNGARIAN:
        return "hu";
    case LANG_ITALIAN:
        return "it";
    case LANG_JAPANESE:
        return "ja";
    case LANG_KOREAN:
        return "ko";
    case LANG_POLISH:
        return "pl";
    case LANG_PORTUGUESE:
        return "pt";
    case LANG_RUSSIAN:
        return "ru";
    case LANG_THAI:
        return "th";
    case LANG_TURKISH:
        return "tr";
    case LANG_UKRAINIAN:
        return "ua";
    case LANG_CHINESE:
        if (SUBLANGID(langId) == SUBLANG_CHINESE_TRADITIONAL || SUBLANGID(langId) == SUBLANG_CHINESE_HONGKONG ||
            SUBLANGID(langId) == SUBLANG_CHINESE_MACAU)
            return "zh-tw";
        return "zh-cn";
    default:
        return "en";
    }
}

[[nodiscard]] std::string DetectGameLanguage()
{
    if (auto language = DetectGameLanguageFromUserSettings(); !language.empty())
        return language;
    return DetectWindowsLanguage();
}

void LoadTranslationFile()
{
    s_allTranslations.clear();
    s_englishTranslations.clear();

    const auto path = s_cetRoot / L"cet_languages.json";
    std::ifstream input(path);
    if (!input)
    {
        Log::Warn("Localization: missing {}, using English fallback", UTF16ToUTF8(path.native()));
        return;
    }

    auto config = nlohmann::json::parse(input, nullptr, false);
    if (config.is_discarded() || !config.is_object())
    {
        Log::Warn("Localization: invalid JSON {}", UTF16ToUTF8(path.native()));
        return;
    }

    for (auto languageIt = config.begin(); languageIt != config.end(); ++languageIt)
    {
        if (!languageIt.value().is_object())
            continue;

        const auto code = NormalizeLanguageCode(languageIt.key());
        if (code.empty())
            continue;
        auto& translations = s_allTranslations[code];
        for (auto stringIt = languageIt.value().begin(); stringIt != languageIt.value().end(); ++stringIt)
        {
            if (stringIt.value().is_string())
                translations[stringIt.key()] = stringIt.value().get<std::string>();
        }
    }

    if (const auto englishIt = s_allTranslations.find("en"); englishIt != s_allTranslations.end())
        s_englishTranslations = englishIt->second;

    Log::Info("Localization: loaded {} languages from {}", s_allTranslations.size(), UTF16ToUTF8(path.native()));
}

// 阿拉伯语基础字母的连接形式表：Isolated / Final / Initial / Medial
struct ArabicForm
{
    char32_t Base;
    char32_t Isolated;
    char32_t Final;
    char32_t Initial;
    char32_t Medial;
};

constexpr ArabicForm s_arabicForms[] = {
    {0x0621, 0xFE80, 0, 0, 0},          {0x0622, 0xFE81, 0xFE82, 0, 0},       {0x0623, 0xFE83, 0xFE84, 0, 0},
    {0x0624, 0xFE85, 0xFE86, 0, 0},     {0x0625, 0xFE87, 0xFE88, 0, 0},       {0x0626, 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C},
    {0x0627, 0xFE8D, 0xFE8E, 0, 0},     {0x0628, 0xFE8F, 0xFE90, 0xFE91, 0xFE92}, {0x0629, 0xFE93, 0xFE94, 0, 0},
    {0x062A, 0xFE95, 0xFE96, 0xFE97, 0xFE98}, {0x062B, 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C}, {0x062C, 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0},
    {0x062D, 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4}, {0x062E, 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8}, {0x062F, 0xFEA9, 0xFEAA, 0, 0},
    {0x0630, 0xFEAB, 0xFEAC, 0, 0},     {0x0631, 0xFEAD, 0xFEAE, 0, 0},       {0x0632, 0xFEAF, 0xFEB0, 0, 0},
    {0x0633, 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4}, {0x0634, 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8}, {0x0635, 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC},
    {0x0636, 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0}, {0x0637, 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4}, {0x0638, 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8},
    {0x0639, 0xFEC9, 0xFECA, 0xFECB, 0xFECC}, {0x063A, 0xFECD, 0xFECE, 0xFECF, 0xFED0}, {0x0641, 0xFED1, 0xFED2, 0xFED3, 0xFED4},
    {0x0642, 0xFED5, 0xFED6, 0xFED7, 0xFED8}, {0x0643, 0xFED9, 0xFEDA, 0xFEDB, 0xFEDC}, {0x0644, 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0},
    {0x0645, 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4}, {0x0646, 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8}, {0x0647, 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC},
    {0x0648, 0xFEED, 0xFEEE, 0, 0},     {0x0649, 0xFEEF, 0xFEF0, 0, 0},       {0x064A, 0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4},
    {0x0671, 0xFB50, 0xFB51, 0, 0},     {0x067E, 0xFB56, 0xFB57, 0xFB58, 0xFB59}, {0x0686, 0xFB7A, 0xFB7B, 0xFB7C, 0xFB7D},
    {0x0698, 0xFB8A, 0xFB8B, 0, 0},     {0x06A9, 0xFB8E, 0xFB8F, 0xFB90, 0xFB91}, {0x06AF, 0xFB92, 0xFB93, 0xFB94, 0xFB95},
    {0x06CC, 0xFBFC, 0xFBFD, 0xFBFE, 0xFBFF},
};

[[nodiscard]] const ArabicForm* FindArabicForm(char32_t acCharacter)
{
    for (const auto& form : s_arabicForms)
    {
        if (form.Base == acCharacter)
            return &form;
    }
    return nullptr;
}

[[nodiscard]] bool IsArabicLetter(char32_t acCharacter)
{
    return FindArabicForm(acCharacter) != nullptr;
}

[[nodiscard]] bool IsArabicMark(char32_t acCharacter)
{
    return (acCharacter >= 0x064B && acCharacter <= 0x065F) || acCharacter == 0x0670 || (acCharacter >= 0x06D6 && acCharacter <= 0x06ED);
}

[[nodiscard]] bool IsArabicCharacter(char32_t acCharacter)
{
    return (acCharacter >= 0x0600 && acCharacter <= 0x06FF) || (acCharacter >= 0x0750 && acCharacter <= 0x077F) ||
           (acCharacter >= 0x08A0 && acCharacter <= 0x08FF) || (acCharacter >= 0xFB50 && acCharacter <= 0xFDFF) ||
           (acCharacter >= 0xFE70 && acCharacter <= 0xFEFF);
}

[[nodiscard]] std::u32string DecodeUtf8(std::string_view acText)
{
    std::u32string result;
    result.reserve(acText.size());
    for (std::size_t index = 0; index < acText.size();)
    {
        const auto first = static_cast<unsigned char>(acText[index]);
        char32_t codepoint = first;
        std::size_t length = 1;
        if ((first & 0xE0) == 0xC0)
        {
            codepoint = first & 0x1F;
            length = 2;
        }
        else if ((first & 0xF0) == 0xE0)
        {
            codepoint = first & 0x0F;
            length = 3;
        }
        else if ((first & 0xF8) == 0xF0)
        {
            codepoint = first & 0x07;
            length = 4;
        }

        if (index + length > acText.size())
            break;
        for (std::size_t offset = 1; offset < length; ++offset)
            codepoint = (codepoint << 6) | (static_cast<unsigned char>(acText[index + offset]) & 0x3F);
        result.push_back(codepoint);
        index += length;
    }
    return result;
}

[[nodiscard]] std::string EncodeUtf8(const std::u32string& acText)
{
    std::string result;
    result.reserve(acText.size() * 3);
    for (const auto codepoint : acText)
    {
        if (codepoint <= 0x7F)
            result.push_back(static_cast<char>(codepoint));
        else if (codepoint <= 0x7FF)
        {
            result.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
            result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        }
        else if (codepoint <= 0xFFFF)
        {
            result.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
            result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        }
        else
        {
            result.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
            result.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
            result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
        }
    }
    return result;
}

[[nodiscard]] std::size_t FindPreviousLetter(const std::u32string& acText, std::size_t acIndex)
{
    while (acIndex > 0)
    {
        --acIndex;
        if (IsArabicMark(acText[acIndex]))
            continue;
        return IsArabicLetter(acText[acIndex]) ? acIndex : std::u32string::npos;
    }
    return std::u32string::npos;
}

[[nodiscard]] std::size_t FindNextLetter(const std::u32string& acText, std::size_t acIndex)
{
    for (++acIndex; acIndex < acText.size(); ++acIndex)
    {
        if (IsArabicMark(acText[acIndex]))
            continue;
        return IsArabicLetter(acText[acIndex]) ? acIndex : std::u32string::npos;
    }
    return std::u32string::npos;
}

[[nodiscard]] char32_t GetLamAlefLigature(char32_t acAlef, bool acJoinedToPrevious)
{
    switch (acAlef)
    {
    case 0x0622:
        return acJoinedToPrevious ? 0xFEF6 : 0xFEF5;
    case 0x0623:
        return acJoinedToPrevious ? 0xFEF8 : 0xFEF7;
    case 0x0625:
        return acJoinedToPrevious ? 0xFEFA : 0xFEF9;
    case 0x0627:
        return acJoinedToPrevious ? 0xFEFC : 0xFEFB;
    default:
        return 0;
    }
}

[[nodiscard]] std::u32string ShapeArabic(const std::u32string& acLogicalText)
{
    std::u32string shaped;
    shaped.reserve(acLogicalText.size());

    for (std::size_t index = 0; index < acLogicalText.size();)
    {
        const auto character = acLogicalText[index];
        const auto* form = FindArabicForm(character);
        if (form == nullptr)
        {
            shaped.push_back(character);
            ++index;
            continue;
        }

        const auto previousIndex = FindPreviousLetter(acLogicalText, index);
        const auto nextIndex = FindNextLetter(acLogicalText, index);
        const bool previousJoinsForward = previousIndex != std::u32string::npos && FindArabicForm(acLogicalText[previousIndex])->Initial != 0;
        const bool nextJoinsBackward = nextIndex != std::u32string::npos && FindArabicForm(acLogicalText[nextIndex])->Final != 0;

        // Lam + Alef 使用专门的连字，避免显示成两个分离字形
        if (character == 0x0644 && nextIndex == index + 1)
        {
            if (const auto ligature = GetLamAlefLigature(acLogicalText[nextIndex], previousJoinsForward); ligature != 0)
            {
                shaped.push_back(ligature);
                index += 2;
                continue;
            }
        }

        char32_t output = form->Isolated;
        if (form->Initial != 0 && form->Medial != 0)
        {
            if (previousJoinsForward && nextJoinsBackward)
                output = form->Medial;
            else if (previousJoinsForward)
                output = form->Final;
            else if (nextJoinsBackward)
                output = form->Initial;
        }
        else if (previousJoinsForward && form->Final != 0)
            output = form->Final;

        shaped.push_back(output);
        ++index;
    }
    return shaped;
}

[[nodiscard]] std::u32string ToRightToLeftVisualOrder(const std::u32string& acShapedText)
{
    struct Token
    {
        std::u32string Text;
        bool IsWord;
    };

    std::vector<Token> tokens;
    for (std::size_t index = 0; index < acShapedText.size();)
    {
        const auto character = acShapedText[index];
        if (character == U' ')
        {
            tokens.push_back({{character}, false});
            ++index;
            continue;
        }

        const bool arabicRun = IsArabicCharacter(character);
        const auto start = index;
        while (index < acShapedText.size() && acShapedText[index] != U' ' && IsArabicCharacter(acShapedText[index]) == arabicRun)
            ++index;
        tokens.push_back({acShapedText.substr(start, index - start), true});
    }

    std::u32string visual;
    visual.reserve(acShapedText.size());
    for (auto tokenIt = tokens.rbegin(); tokenIt != tokens.rend(); ++tokenIt)
    {
        if (!tokenIt->IsWord)
        {
            visual.push_back(U' ');
            continue;
        }

        if (!tokenIt->Text.empty() && IsArabicCharacter(tokenIt->Text.front()))
            visual.append(tokenIt->Text.rbegin(), tokenIt->Text.rend());
        else
            visual.append(tokenIt->Text);
    }
    return visual;
}

[[nodiscard]] TranslationMap PrepareTranslationMap(const TranslationMap& acSource, bool acRightToLeft)
{
    if (!acRightToLeft)
        return acSource;

    TranslationMap result;
    result.reserve(acSource.size());
    for (const auto& [key, value] : acSource)
        result.emplace(key, Localization::PrepareText(value));
    return result;
}

void ApplyActiveLanguage()
{
    s_effective = s_setting == "auto" ? s_gameLanguage : NormalizeLanguageCode(s_setting);
    if (s_effective.empty())
        s_effective = "en";
    if (!Localization::IsKnownLanguage(s_effective))
        s_effective = "en";

    s_activeTranslations.clear();
    if (const auto languageIt = s_allTranslations.find(s_effective); languageIt != s_allTranslations.end())
        s_activeTranslations = PrepareTranslationMap(languageIt->second, Localization::IsRightToLeft());
}
} // namespace

namespace Localization
{
void Initialize(const Paths& acPaths, const std::string& acSetting)
{
    s_cetRoot = acPaths.CETRoot();
    LoadTranslationFile();

    s_gameLanguage = DetectGameLanguage();
    s_setting = acSetting.empty() ? "auto" : acSetting;
    if (s_setting != "auto")
    {
        const auto normalized = NormalizeLanguageCode(s_setting);
        s_setting = normalized.empty() ? "auto" : normalized;
    }
    ApplyActiveLanguage();

    Log::Info("Localization: game language {}, setting {}, effective {}", s_gameLanguage, s_setting, s_effective);
}

void Reload()
{
    LoadTranslationFile();
    ApplyActiveLanguage();
}

bool SetLanguage(const std::string& acSetting)
{
    auto setting = acSetting.empty() ? std::string{"auto"} : acSetting;
    if (setting == "auto")
        s_gameLanguage = DetectGameLanguage();
    else
    {
        const auto normalized = NormalizeLanguageCode(setting);
        if (normalized.empty() || !IsKnownLanguage(normalized))
            return false;
        setting = normalized;
    }

    s_setting = std::move(setting);
    ApplyActiveLanguage();
    Log::Info("Localization: language changed to setting {}, effective {}", s_setting, s_effective);
    return true;
}

bool SetGameLanguageFromGameSettings(std::string_view acCode)
{
    const auto normalized = NormalizeLanguageCode(acCode);
    if (normalized.empty() || !IsKnownLanguage(normalized))
        return false;

    const auto previousEffective = s_effective;
    const auto gameLanguageChanged = normalized != s_gameLanguage;
    s_gameLanguage = normalized;

    // 只更新自动模式的实际语言；手动模式仍保持用户选择。
    if (s_setting == "auto")
        ApplyActiveLanguage();

    if (gameLanguageChanged)
        Log::Info("Localization: game settings language {}, effective {}", s_gameLanguage, s_effective);

    return s_effective != previousEffective;
}

const std::string& GetSetting()
{
    return s_setting;
}

const std::string& GetEffectiveLanguage()
{
    return s_effective;
}

bool IsRightToLeft()
{
    return GetLanguageInfo(s_effective).RightToLeft;
}

bool IsKnownLanguage(std::string_view acCode)
{
    const auto code = NormalizeLanguageCode(acCode);
    return !code.empty() && std::ranges::any_of(s_languages, [&code](const LanguageInfo& language) { return code == language.Code; });
}

const LanguageInfo& GetLanguageInfo(std::string_view acCode)
{
    return FindLanguage(acCode);
}

const std::vector<LanguageInfo>& GetLanguages()
{
    return s_languages;
}

std::string GetLanguageDisplayName(std::string_view acCode)
{
    // 只显示 ASCII 菜单名，任何当前字体都能完整渲染，不会因缺少原生文字字形出现问号。
    return GetLanguageInfo(acCode).MenuName;
}

std::string GetAutoDisplayName()
{
    auto result = std::string(T("settings.language_auto_resolved"));
    if (const auto position = result.find("%s"); position != std::string::npos)
        result.replace(position, 2, GetLanguageDisplayName(s_effective));
    return result;
}

const char* T(std::string_view acKey)
{
    if (const auto activeIt = s_activeTranslations.find(std::string(acKey)); activeIt != s_activeTranslations.end())
        return activeIt->second.c_str();
    if (const auto englishIt = s_englishTranslations.find(std::string(acKey)); englishIt != s_englishTranslations.end())
        return englishIt->second.c_str();

    static thread_local std::string missingKey;
    missingKey.assign(acKey);
    return missingKey.c_str();
}

std::string PrepareText(std::string_view acText)
{
    const auto decoded = DecodeUtf8(acText);
    if (std::ranges::none_of(decoded, [](const char32_t character) { return IsArabicCharacter(character); }))
        return std::string(acText);

    return EncodeUtf8(ToRightToLeftVisualOrder(ShapeArabic(decoded)));
}
} // namespace Localization
