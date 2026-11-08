#pragma once
#include <string>
#include <vector>
#include <memory>
#include "openmat/session.hpp"
#include "font_manager.hpp"
#include "editor.hpp"
#include "cmd_terminal.hpp"
#include "plot2d.hpp"
#include "plot3d.hpp"
#include "settings_panel.hpp"

namespace openmat::ide {

class App {
public:
  App();
  void init();
  void drawFrame();

  FontManager& fontManager() { return fontManager_; }

private:
  void drawDockspace();
  void drawToolstrip();
  void drawWorkspace();
  void drawCurrentFolder();
  void drawHistory();
  void drawHelpModal();
  void processKeyboardShortcuts();

  void executeCommandLine(const std::string& line);
  void executeEditorCode();
  void executeSelectedCode();

  Session session_;
  FontManager fontManager_;
  CodeEditor editor_;
  CommandTerminal terminal_;
  Plot2D plot2d_;
  Plot3D plot3d_;
  SettingsPanel settings_;

  bool firstLayout_ = true;
  bool showSettings_ = false;
  bool showHelpModal_ = false;
  bool figure2dOpen_ = true;
  bool figure3dOpen_ = false; // Opens when 3D plot is requested
};

} // namespace openmat::ide
