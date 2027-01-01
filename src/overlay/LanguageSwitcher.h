#pragma once

// 应用并保存 CET 界面语言，同时刷新绑定文案与 ImGui 字体。
// 设置页和工具栏语言窗口共用此入口，避免两处逻辑分叉。
[[nodiscard]] bool ApplyInterfaceLanguage(Options& aOptions, const std::string& acLanguage);