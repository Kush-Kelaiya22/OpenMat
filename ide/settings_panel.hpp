#pragma once
#include "font_manager.hpp"
#include "editor.hpp"
#include "plot2d.hpp"
#include "plot3d.hpp"

namespace openmat {
class Session;
}

namespace openmat::ide {

enum class UITheme {
  DarkMode,
  MatlabLight,
  Slate
};

class SettingsPanel {
public:
  SettingsPanel();

  void render(bool* p_open, FontManager& fontMgr, CodeEditor& editor, Plot2D& plot2d, Plot3D& plot3d, openmat::Session* session = nullptr);

  UITheme currentTheme() const { return currentTheme_; }
  void applyTheme(UITheme theme, CodeEditor* editor = nullptr, Plot2D* plot2d = nullptr, Plot3D* plot3d = nullptr);

private:
  UITheme currentTheme_ = UITheme::DarkMode;
};

} // namespace openmat::ide
