#pragma once
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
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
  void drawMatlabRibbon();
  void drawStatusBar();
  void drawWorkspace();
  void drawCurrentFolder();
  void drawHistory();
  void drawHelpModal();
  void drawFunctionBrowser();
  void processKeyboardShortcuts();

  // File & Folder Operations
  void actionNewFile();
  void actionOpenFile(const std::string& path = "");
  void actionOpenFolder();
  void actionSaveFile();
  void actionSaveAsFile(const std::string& path = "");
  void actionCloseFile();
  void changeCurrentFolder(const std::filesystem::path& newPath);

  void drawOpenFileModal();
  void drawSaveAsModal();
  void drawCloseConfirmModal();

  // Folder Operations & Modals
  void drawNewFileModal();
  void drawNewFolderModal();
  void drawRenameModal();
  void drawDeleteConfirmModal();

  void executeCommandLine(const std::string& line);
  void executeEditorCode();
  void executeSelectedCode();

  enum class PendingAction {
    None,
    NewFile,
    OpenFile,
    CloseFile
  };
  void executePendingAction();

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
  bool showFunctionBrowser_ = false;
  bool figure2dOpen_ = false; // Closed by default on launch
  bool figure3dOpen_ = false; // Closed by default on launch

  // File Dialog State
  bool showOpenFileModal_ = false;
  bool showSaveAsModal_ = false;
  bool showCloseConfirmModal_ = false;
  std::string openFileSelectedPath_;
  char saveAsFilenameBuf_[256] = "untitled.m";
  char openFileFilterBuf_[128] = "";
  PendingAction pendingAction_ = PendingAction::None;
  std::string pendingOpenPath_;

  // Current Folder State
  std::filesystem::path currentFolder_;
  char folderPathInputBuf_[512] = "";
  char folderFilterBuf_[128] = "";
  bool showNewFileModal_ = false;
  bool showNewFolderModal_ = false;
  bool showRenameModal_ = false;
  bool showDeleteConfirmModal_ = false;
  char newFileNameBuf_[128] = "script.m";
  char newFolderNameBuf_[128] = "new_folder";
  char renameTargetBuf_[256] = "";
  std::string targetItemPath_;

  // Quick Equation Input State (for Ribbon & Equations Tab)
  char eqNameBuf_[64] = "f";
  char eqParamsBuf_[64] = "x";
  char eqExprBuf_[256] = "sin(x) + 0.25*x.^2";
  char eqDomainBuf_[64] = "[-5, 5]";
  int ribbonTab_ = 0; // 0 = HOME, 1 = PLOTS, 2 = EQUATIONS
  std::string statusText_ = "Ready";

  // Function Browser State
  char fnSearchBuf_[128] = "";
  int selectedHelpIdx_ = 0;
  std::string selectedCategory_ = "All";
};

} // namespace openmat::ide
