#pragma once

#include "Image.h"

#include <span>

struct Paths;

struct PatchesSettings
{
    void Load(const nlohmann::json& aConfig);
    nlohmann::json Save() const;
    void ResetToDefaults();

    [[nodiscard]] auto operator<=>(const PatchesSettings&) const = default;

    bool AsyncCompute{false};
    bool Antialiasing{false};
    bool DisableVignette{false};
    bool DisableBoundaryTeleport{false};
    bool DisableWin7Vsync{false};
};

struct FontLanguageInfo
{
    std::string_view Key;
    std::string_view Label;
    std::wstring_view FontFile;
    const ImWchar* (*GetGlyphRanges)(ImFontAtlas&);
    std::array<LANGID, 2> LangIds{};
};

struct FontSettings
{
    void Load(const nlohmann::json& aConfig);
    nlohmann::json Save() const;
    void ResetToDefaults();

    [[nodiscard]] static std::span<const FontLanguageInfo> GetSupportedLanguages() noexcept;
    [[nodiscard]] static const FontLanguageInfo* FindLanguage(std::string_view aLanguage) noexcept;
    [[nodiscard]] static const FontLanguageInfo& ResolveLanguage(std::string_view aLanguage, LANGID aSystemLangId);

    [[nodiscard]] auto operator<=>(const FontSettings&) const = default;

    std::string Path{};
    std::string Language{"Default"};
    float BaseSize{18.0f};
    int32_t OversampleHorizontal{3};
    int32_t OversampleVertical{1};
};

struct DeveloperSettings
{
    void Load(const nlohmann::json& aConfig);
    nlohmann::json Save() const;
    void ResetToDefaults();

    [[nodiscard]] auto operator<=>(const DeveloperSettings&) const = default;

    bool RemoveDeadBindings{true};
    bool EnableImGuiAssertions{false};
    bool DumpGameOptions{false};
    uint64_t MaxLinesConsoleHistory{1000};
    bool PersistentConsole{true};
    bool EnableJIT{true};
    bool EnableWindowDocking{true};
    bool EnableScreenDocking{true};
    bool DockOnlyWithShift{false};
};

struct Options
{
    Options(Paths& aPaths);
    ~Options() = default;

    void Load();
    void Save() const;
    void ResetToDefaults();

    Image GameImage;
    bool ExeValid{false};

    PatchesSettings Patches{};
    FontSettings Font{};
    DeveloperSettings Developer{};

private:
    Paths& m_paths;
};
