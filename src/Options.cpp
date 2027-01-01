#include <stdafx.h>

#include "config/CETVersion.h"
#include "Paths.h"
#include "Utils.h"
#include "overlay/Localization.h"
#include "RED4ext/Api/v1/Runtime.hpp"

void PatchesSettings::Load(const nlohmann::json& aConfig)
{
    AsyncCompute = aConfig.value("disable_async_compute", AsyncCompute);
    Antialiasing = aConfig.value("disable_antialiasing", Antialiasing);
    DisableVignette = aConfig.value("disable_vignette", DisableVignette);
    DisableBoundaryTeleport = aConfig.value("disable_boundary_teleport", DisableBoundaryTeleport);
    DisableWin7Vsync = aConfig.value("disable_win7_vsync", DisableWin7Vsync);
}

nlohmann::json PatchesSettings::Save() const
{
    return {
        {"disable_async_compute", AsyncCompute},  {"disable_antialiasing", Antialiasing},
        {"disable_vignette", DisableVignette},    {"disable_boundary_teleport", DisableBoundaryTeleport},
        {"disable_win7_vsync", DisableWin7Vsync},
    };
}

void PatchesSettings::ResetToDefaults()
{
    *this = {};
}

void FontSettings::Load(const nlohmann::json& aConfig)
{
    Path = aConfig.value("path", Path);
    Language = aConfig.value("language", Language);
    BaseSize = aConfig.value("base_size", BaseSize);
    OversampleHorizontal = aConfig.value("oversample_horizontal", OversampleHorizontal);
    OversampleVertical = aConfig.value("oversample_vertical", OversampleVertical);
}

nlohmann::json FontSettings::Save() const
{
    return {{"path", Path}, {"language", Language}, {"base_size", BaseSize}, {"oversample_horizontal", OversampleHorizontal}, {"oversample_vertical", OversampleVertical}};
}

void FontSettings::ResetToDefaults()
{
    *this = {};
}

std::span<const FontLanguageInfo> FontSettings::GetSupportedLanguages() noexcept
{
    static constexpr ImWchar s_cArabicGlyphRanges[] = {
        0x0020, 0x00FF, 0x0600, 0x06FF, 0x0750, 0x077F, 0x08A0, 0x08FF, 0xFB50, 0xFDFF, 0xFE70, 0xFEFF, 0,
    };

    static constexpr FontLanguageInfo s_cLanguages[] = {
        {"Default", "System Default", L"NotoSans-Regular.ttf",
         [](ImFontAtlas& aAtlas)
         {
             return aAtlas.GetGlyphRangesDefault();
         }},
        {"Arabic", "Arabic", L"NotoSansArabic-Regular.ttf", [](ImFontAtlas&) -> const ImWchar* { return s_cArabicGlyphRanges; }, {MAKELANGID(LANG_ARABIC, SUBLANG_DEFAULT)}},
        {"ChineseFull",
         "Chinese (Traditional)",
         L"NotoSansTC-Regular.otf",
         [](ImFontAtlas& aAtlas) { return aAtlas.GetGlyphRangesChineseFull(); },
         {MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_TRADITIONAL)}},
        {"ChineseSimplifiedCommon",
         "Chinese (Simplified)",
         L"NotoSansSC-Regular.otf",
         [](ImFontAtlas& aAtlas) { return aAtlas.GetGlyphRangesChineseSimplifiedCommon(); },
         {MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED)}},
        {"Japanese", "Japanese", L"NotoSansJP-Regular.otf", [](ImFontAtlas& aAtlas) { return aAtlas.GetGlyphRangesJapanese(); }, {MAKELANGID(LANG_JAPANESE, SUBLANG_DEFAULT)}},
        {"Korean", "Korean", L"NotoSansKR-Regular.otf", [](ImFontAtlas& aAtlas) { return aAtlas.GetGlyphRangesKorean(); }, {MAKELANGID(LANG_KOREAN, SUBLANG_DEFAULT)}},
        {"Cyrillic",
         "Cyrillic",
         L"NotoSans-Regular.ttf",
         [](ImFontAtlas& aAtlas) { return aAtlas.GetGlyphRangesCyrillic(); },
         {MAKELANGID(LANG_BELARUSIAN, SUBLANG_DEFAULT), MAKELANGID(LANG_RUSSIAN, SUBLANG_DEFAULT)}},
        {"Thai", "Thai", L"NotoSansThai-Regular.ttf", [](ImFontAtlas& aAtlas) { return aAtlas.GetGlyphRangesThai(); }, {MAKELANGID(LANG_THAI, SUBLANG_DEFAULT)}},
        {"Vietnamese",
         "Vietnamese",
         L"NotoSans-Regular.ttf",
         [](ImFontAtlas& aAtlas) { return aAtlas.GetGlyphRangesVietnamese(); },
         {MAKELANGID(LANG_VIETNAMESE, SUBLANG_DEFAULT)}},
    };
    return s_cLanguages;
}

const FontLanguageInfo* FontSettings::FindLanguage(std::string_view aLanguage) noexcept
{
    for (const auto& language : GetSupportedLanguages())
    {
        if (language.Key == aLanguage)
            return &language;
    }
    return nullptr;
}

const FontLanguageInfo& FontSettings::ResolveLanguage(std::string_view aLanguage, LANGID aSystemLangId)
{
    const auto languages = GetSupportedLanguages();
    if (const auto* pLanguage = FindLanguage(aLanguage))
    {
        if (pLanguage->Key != "Default")
            return *pLanguage;
    }
    else
    {
        Log::Warn("FontSettings::ResolveLanguage() - Unknown font language '{}', falling back to system default.", aLanguage);
    }

    if (aSystemLangId != 0)
    {
        for (const auto& language : languages)
        {
            for (const auto langId : language.LangIds)
            {
                if (langId == aSystemLangId || (PRIMARYLANGID(langId) == LANG_ARABIC && PRIMARYLANGID(aSystemLangId) == LANG_ARABIC))
                    return language;
            }
        }
    }

    return languages[0];
}

void LocalizationSettings::Load(const nlohmann::json& aConfig)
{
    Language = aConfig.value("language", Language);
}

nlohmann::json LocalizationSettings::Save() const
{
    return {{"language", Language}};
}

void LocalizationSettings::ResetToDefaults()
{
    *this = {};
}

void DeveloperSettings::Load(const nlohmann::json& aConfig)
{
    RemoveDeadBindings = aConfig.value("remove_dead_bindings", RemoveDeadBindings);
    EnableImGuiAssertions = aConfig.value("enable_imgui_assertions", EnableImGuiAssertions);
    DumpGameOptions = aConfig.value("dump_game_options", DumpGameOptions);
    MaxLinesConsoleHistory = aConfig.value("max_lines_console_history", MaxLinesConsoleHistory);
    PersistentConsole = aConfig.value("persistent_console", PersistentConsole);
    EnableJIT = aConfig.value("enable_jit", EnableJIT);
    EnableWindowDocking = aConfig.value("enable_window_docking", EnableWindowDocking);
    EnableScreenDocking = aConfig.value("enable_screen_docking", EnableScreenDocking);
    DockOnlyWithShift = aConfig.value("dock_only_with_shift", DockOnlyWithShift);

    // set global "Enable ImGui Assertions"
    g_ImGuiAssertionsEnabled = EnableImGuiAssertions;
}

nlohmann::json DeveloperSettings::Save() const
{
    // set global "Enable ImGui Assertions"
    g_ImGuiAssertionsEnabled = EnableImGuiAssertions;

    return {{"remove_dead_bindings", RemoveDeadBindings},          {"enable_imgui_assertions", EnableImGuiAssertions}, {"dump_game_options", DumpGameOptions},
            {"max_lines_console_history", MaxLinesConsoleHistory}, {"persistent_console", PersistentConsole},          {"enable_jit", EnableJIT},
            {"enable_window_docking", EnableWindowDocking},        {"enable_screen_docking", EnableScreenDocking}, {"dock_only_with_shift", DockOnlyWithShift}};
}

void DeveloperSettings::ResetToDefaults()
{
    *this = {};

    // set global "Enable ImGui Assertions"
    g_ImGuiAssertionsEnabled = EnableImGuiAssertions;
}

void Options::Load()
{
    const auto path = GetAbsolutePath(m_paths.Config(), "", false);
    if (path.empty())
        return;

    std::ifstream configFile(path);
    if (!configFile)
        return;

    auto config = nlohmann::json::parse(configFile, nullptr, false);

    if (config.is_discarded())
    {
        Log::Warn("Failed to parse config.json, using default config instead.");
        return;
    }

    // patches config
    const auto& patchesConfig = config["patches"];
    if (!patchesConfig.empty())
        Patches.Load(patchesConfig);

    // font config
    const auto& fontConfig = config["font"];
    if (!fontConfig.empty())
        Font.Load(fontConfig);

    // UI localization config
    const auto& localizationConfig = config["localization"];
    if (!localizationConfig.empty())
        UiLocalization.Load(localizationConfig);

    // developer config
    const auto& developerConfig = config["developer"];
    if (!developerConfig.empty())
        Developer.Load(developerConfig);
}

void Options::Save() const
{
    nlohmann::json config = {{"patches", Patches.Save()}, {"font", Font.Save()}, {"localization", UiLocalization.Save()}, {"developer", Developer.Save()}};

    const auto path = GetAbsolutePath(m_paths.Config(), "", true);
    std::ofstream o(path);
    o << config.dump(4) << std::endl;
}

void Options::ResetToDefaults()
{
    Patches.ResetToDefaults();
    Font.ResetToDefaults();
    UiLocalization.ResetToDefaults();
    Developer.ResetToDefaults();

    Save();
}

Options::Options(Paths& aPaths)
    : m_paths(aPaths)
{
    const auto* exePathStr = aPaths.Executable().native().c_str();
    const auto verInfoSz = GetFileVersionInfoSize(exePathStr, nullptr);
    if (verInfoSz)
    {
        const auto verInfo = std::make_unique<BYTE[]>(verInfoSz);
        if (GetFileVersionInfo(exePathStr, 0, verInfoSz, verInfo.get()))
        {
            struct
            {
                WORD Language;
                WORD CodePage;
            }* pTranslations;

            UINT transBytes = 0;
            if (VerQueryValue(verInfo.get(), TEXT("\\VarFileInfo\\Translation"), reinterpret_cast<void**>(&pTranslations), &transBytes))
            {
                UINT dummy;
                TCHAR* productName = nullptr;
                TCHAR subBlock[64];
                for (UINT i = 0; i < (transBytes / sizeof(*pTranslations)); i++)
                {
                    _stprintf(subBlock, TEXT("\\StringFileInfo\\%04x%04x\\ProductName"), pTranslations[i].Language, pTranslations[i].CodePage);
                    if (VerQueryValue(verInfo.get(), subBlock, reinterpret_cast<void**>(&productName), &dummy))
                        if (_tcscmp(productName, TEXT("Cyberpunk 2077")) == 0)
                        {
                            ExeValid = true;
                            break;
                        }
                }
            }
        }
    }
    // check if exe name matches in case previous check fails
    ExeValid = ExeValid || aPaths.Executable().filename() == "Cyberpunk2077.exe";

    if (!ExeValid)
        throw std::runtime_error("Not Cyberpunk2077.exe");

    set_default_logger(CreateLogger(GetAbsolutePath(L"cyber_engine_tweaks.log", m_paths.CETRoot(), true), "main", nullptr, "[%Y-%m-%d %H:%M:%S UTC%z] [%l] [%!] [%t] %v"));

    Log::Info("Cyber Engine Tweaks is starting...");

    GameImage.Initialize();

    if (GameImage.FileVersion.major != 0)
    {
        Log::Info("CET version {}", CET_VERSION_FULL);
        Log::Info("Game version {}.{}.{}.{}", GameImage.FileVersion.major, GameImage.FileVersion.minor, GameImage.FileVersion.build, GameImage.FileVersion.revision);
        Log::Info("Root path: \"{}\"", UTF16ToUTF8(aPaths.GameRoot().native()));
        Log::Info("Cyber Engine Tweaks path: \"{}\"", UTF16ToUTF8(aPaths.CETRoot().native()));
        Log::Info("Lua scripts search path: \"{}\"", UTF16ToUTF8(aPaths.ModsRoot().native()));

        if (!Image::IsVettedBuild(GameImage.FileVersion))
        {
            const auto [smajor, sminor] = Image::GetSupportedVersion();
            Log::Error("Unsupported game version! Only {}.{:02d} is supported.", smajor, sminor);
            throw std::runtime_error("Unsupported version");
        }
    }
    else
    {
        Log::Info("Unknown Game Version, update the mod");
        throw std::runtime_error("Unknown version");
    }

    Load();
    Save();

    // Initialize localization before widgets construct so titles resolve immediately.
    Localization::Initialize(m_paths, UiLocalization.Language);
}
