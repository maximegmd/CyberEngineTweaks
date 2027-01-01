#include <stdafx.h>

#include "LanguageSwitcher.h"

#include "Localization.h"
#include "widgets/Bindings.h"

#include <CET.h>

#include <d3d12/D3D12.h>

namespace
{
std::string MapToFontLanguageKey(std::string_view acCode)
{
    if (acCode == "zh-cn")
        return "ChineseSimplifiedCommon";
    if (acCode == "zh-tw")
        return "ChineseFull";
    if (acCode == "ar")
        return "Arabic";
    if (acCode == "ja")
        return "Japanese";
    if (acCode == "ko")
        return "Korean";
    if (acCode == "ru" || acCode == "ua")
        return "Cyrillic";
    if (acCode == "th")
        return "Thai";
    return "Default";
}
} // namespace

bool ApplyInterfaceLanguage(Options& aOptions, const std::string& acLanguage)
{
    if (!Localization::SetLanguage(acLanguage))
        return false;

    // Persist normalized setting ("auto" or a canonical language code).
    aOptions.UiLocalization.Language = Localization::GetSetting();

    // Sync upstream PR #1096 font language selector so glyphs reload immediately.
    if (aOptions.UiLocalization.Language == "auto")
        aOptions.Font.Language = "Default";
    else
        aOptions.Font.Language = MapToFontLanguageKey(Localization::GetEffectiveLanguage());

    aOptions.Save();

    Bindings::RefreshLocalizedText();
    CET::Get().GetD3D12().RequestFontReload();
    return true;
}
