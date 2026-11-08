#pragma once
#include "font_manager.hpp"
#include "editor.hpp"
#include "plot2d.hpp"
#include "plot3d.hpp"

namespace openmat::ide {

enum class UITheme {
  MatlabLight,
  DarkMode,
  Slate
};

class SettingsPanel {
public:
  SettingsPanel();

  void render(bool* p_open, FontManager& fontMgr, CodeEditor& editor, Plot2D& plot2d, Plot3D& plot3d);

  UITheme currentTheme() const { return currentTheme_; }
  void applyTheme(UITheme theme, CodeEditor* editor = nullptr);

private:
  UITheme currentTheme_ = UITheme::MatlabLight;
};

} // namespace openmat::ide
