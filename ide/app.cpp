#include "app.hpp"
#include "native_dialogs.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <cstring>
#include <cctype>
#include "imgui.h"
#include "imgui_internal.h"
#include "openmat/version.hpp"
#include "openmat/backend.hpp"

namespace openmat::ide {

namespace {

std::string trim(const std::string& str) {
  size_t first = str.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return "";
  size_t last = str.find_last_not_of(" \t\r\n");
  return str.substr(first, (last - first + 1));
}

} // namespace

App::App() {
  std::error_code ec;
  currentFolder_ = std::filesystem::current_path(ec);
  std::string curStr = currentFolder_.string();
#ifdef _WIN32
  strncpy_s(folderPathInputBuf_, curStr.c_str(), sizeof(folderPathInputBuf_) - 1);
#else
  strncpy(folderPathInputBuf_, curStr.c_str(), sizeof(folderPathInputBuf_) - 1);
#endif

  // Synchronize plot retention callback with 2D and 3D visualization windows
  session_.setPlotClearCallback([this](bool is3D) {
    if (is3D) {
      if (!plot3d_.holdState) {
        plot3d_.clearAll();
      }
    } else {
      if (!plot2d_.holdState) {
        plot2d_.clear();
      }
    }
  });

  // 1. Connect session 2D plot callback
  session_.setPlot2DCallback([this](const std::string& name, const std::vector<double>& x, const std::vector<double>& y) {
    plot2d_.addSeries(name, x, y);
    figure2dOpen_ = true;
  });

  // 2. Connect session 3D surface plot callback (surf / mesh / peaks)
  session_.setPlot3DCallback([this](const std::string& title, size_t rows, size_t cols, const std::vector<double>& z) {
    SurfaceData sd;
    sd.title = title;
    sd.rows = rows;
    sd.cols = cols;
    sd.Z = z;
    sd.X.resize(rows * cols);
    sd.Y.resize(rows * cols);

    double minZ = 1e9, maxZ = -1e9;
    for (size_t r = 0; r < rows; ++r) {
      double y = static_cast<double>(r);
      for (size_t c = 0; c < cols; ++c) {
        double x = static_cast<double>(c);
        size_t idx = r * cols + c;
        sd.X[idx] = x;
        sd.Y[idx] = y;
        minZ = std::min(minZ, z[idx]);
        maxZ = std::max(maxZ, z[idx]);
      }
    }
    sd.minZ = minZ;
    sd.maxZ = maxZ;

    plot3d_.setSurface(sd);
    figure3dOpen_ = true;
  });

  // 3. Connect session 3D curve plot callback (plot3)
  session_.setPlot3DCurveCallback([this](const std::string& name, const std::vector<double>& x,
                                         const std::vector<double>& y, const std::vector<double>& z) {
    plot3d_.addCurve(name, x, y, z);
    figure3dOpen_ = true;
  });
}

void App::init() {
  fontManager_.updateFontIfNeeded();
  settings_.applyTheme(UITheme::DarkMode, &editor_, &plot2d_, &plot3d_);
}

void App::processKeyboardShortcuts() {
  ImGuiIO& io = ImGui::GetIO();
  bool ctrl = io.KeyCtrl;
  bool shift = io.KeyShift;

  // F1: Help / Shortcuts Cheat Sheet Modal
  if (ImGui::IsKeyPressed(ImGuiKey_F1, false)) {
    showHelpModal_ = !showHelpModal_;
  }

  // F5: Run Script
  if (ImGui::IsKeyPressed(ImGuiKey_F5, false)) {
    executeEditorCode();
  }

  // F9: Evaluate Selection or Current Line
  if (ImGui::IsKeyPressed(ImGuiKey_F9, false)) {
    executeSelectedCode();
  }

  // F10: Toggle Plot Window (2D <-> 3D)
  if (ImGui::IsKeyPressed(ImGuiKey_F10, false)) {
    if (figure3dOpen_ && !figure2dOpen_) {
      figure2dOpen_ = true;
      figure3dOpen_ = false;
    } else {
      figure3dOpen_ = true;
      figure2dOpen_ = false;
    }
  }

  // F12: Toggle Breakpoint on current line
  if (ImGui::IsKeyPressed(ImGuiKey_F12, false)) {
    editor_.toggleBreakpointAtCursor();
  }

  // Ctrl+N: New Script
  if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_N, false)) {
    actionNewFile();
  }

  // Ctrl+O: Open Script File
  if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_O, false)) {
    actionOpenFile();
  }

  // Ctrl+S: Save Script
  if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_S, false)) {
    actionSaveFile();
  }

  // Ctrl+Shift+S: Save As Script (Native OS Save Dialog)
  if (ctrl && shift && ImGui::IsKeyPressed(ImGuiKey_S, false)) {
    actionSaveAsFile("");
  }

  // Ctrl+Z: Undo
  if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
    if (editor_.hasFileOpen() && editor_.canUndo()) {
      editor_.undo();
    }
  }

  // Ctrl+Y or Ctrl+Shift+Z: Redo
  if ((ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_Y, false)) ||
      (ctrl && shift && ImGui::IsKeyPressed(ImGuiKey_Z, false))) {
    if (editor_.hasFileOpen() && editor_.canRedo()) {
      editor_.redo();
    }
  }

  // Ctrl+W: Close File
  if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_W, false)) {
    actionCloseFile();
  }

  // Ctrl+L: Clear Command Window screen (clc)
  if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_L, false)) {
    terminal_.clear();
  }

  // Ctrl+Enter: Evaluate selection or current line
  if (ctrl && !shift && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false))) {
    executeSelectedCode();
  }

  // Ctrl+,: Preferences & Settings
  if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_Comma, false)) {
    showSettings_ = !showSettings_;
  }

  // Ctrl+Shift+D: Toggle Dark / Light Theme
  if (ctrl && shift && ImGui::IsKeyPressed(ImGuiKey_D, false)) {
    bool isDark = (settings_.currentTheme() == UITheme::DarkMode);
    settings_.applyTheme(isDark ? UITheme::MatlabLight : UITheme::DarkMode, &editor_, &plot2d_, &plot3d_);
  }

  // Ctrl+Shift+G: Toggle Plot Grid
  if (ctrl && shift && ImGui::IsKeyPressed(ImGuiKey_G, false)) {
    plot2d_.showGrid = !plot2d_.showGrid;
    plot3d_.showGrid = !plot3d_.showGrid;
  }

  // Ctrl+Shift+L: Reset Desktop Layout
  if (ctrl && shift && ImGui::IsKeyPressed(ImGuiKey_L, false)) {
    firstLayout_ = true;
  }

  // Ctrl+= or Ctrl++: Increase Font Size
  if (ctrl && (ImGui::IsKeyPressed(ImGuiKey_Equal, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadAdd, false))) {
    fontManager_.setFontSize(fontManager_.fontSize() + 1.0f);
  }

  // Ctrl+-: Decrease Font Size
  if (ctrl && (ImGui::IsKeyPressed(ImGuiKey_Minus, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract, false))) {
    fontManager_.setFontSize(fontManager_.fontSize() - 1.0f);
  }
}

void App::drawFrame() {
  processKeyboardShortcuts();

  // Handle Editor toolbar action requests
  if (editor_.requestRun) {
    editor_.requestRun = false;
    executeEditorCode();
  }
  if (editor_.requestEval) {
    editor_.requestEval = false;
    executeSelectedCode();
  }
  if (editor_.requestNew) {
    editor_.requestNew = false;
    actionNewFile();
  }
  if (editor_.requestOpen) {
    editor_.requestOpen = false;
    actionOpenFile();
  }
  if (editor_.requestSave) {
    editor_.requestSave = false;
    actionSaveFile();
  }
  if (editor_.requestSaveAs) {
    editor_.requestSaveAs = false;
    std::string name = std::filesystem::path(editor_.getFilePath()).filename().string();
    if (name.empty()) name = "untitled.m";
#ifdef _WIN32
    strncpy_s(saveAsFilenameBuf_, name.c_str(), sizeof(saveAsFilenameBuf_) - 1);
#else
    strncpy(saveAsFilenameBuf_, name.c_str(), sizeof(saveAsFilenameBuf_) - 1);
#endif
    showSaveAsModal_ = true;
  }
  if (editor_.requestClose) {
    editor_.requestClose = false;
    actionCloseFile();
  }

  drawDockspace();
  drawCurrentFolder();
  editor_.render("Editor");
  terminal_.render("Command Window", [this](const std::string& cmd) {
    executeCommandLine(cmd);
  });
  drawWorkspace();
  drawHistory();

  // Visualization windows
  if (figure2dOpen_) {
    plot2d_.holdState = session_.isHoldOn();
    plot2d_.render("Figure 1 (2D Plot)", &figure2dOpen_);
    session_.setHoldOn(plot2d_.holdState);
    plot3d_.holdState = plot2d_.holdState;
  }
  if (figure3dOpen_) {
    plot3d_.holdState = session_.isHoldOn();
    plot3d_.render("Figure 2 (3D View)", &figure3dOpen_);
    session_.setHoldOn(plot3d_.holdState);
    plot2d_.holdState = plot3d_.holdState;
  }

  // Preferences & Settings Dialog
  if (showSettings_) {
    settings_.render(&showSettings_, fontManager_, editor_, plot2d_, plot3d_, &session_);
  }

  // Help & Shortcuts Modal
  if (showHelpModal_) {
    drawHelpModal();
  }

  // File Operations Modals
  if (showOpenFileModal_) {
    drawOpenFileModal();
  }
  if (showSaveAsModal_) {
    drawSaveAsModal();
  }
  if (showCloseConfirmModal_) {
    drawCloseConfirmModal();
  }

  // Folder Operations Modals
  if (showNewFileModal_) {
    drawNewFileModal();
  }
  if (showNewFolderModal_) {
    drawNewFolderModal();
  }
  if (showRenameModal_) {
    drawRenameModal();
  }
  if (showDeleteConfirmModal_) {
    drawDeleteConfirmModal();
  }
}

void App::drawHelpModal() {
  ImGui::SetNextWindowSize(ImVec2(580, 520), ImGuiCond_FirstUseEver);
  ImGui::SetNextWindowSizeConstraints(ImVec2(400.0f, 300.0f), ImVec2(1920.0f, 1080.0f));
  if (ImGui::Begin("Keyboard Shortcuts & Help (F1)", &showHelpModal_)) {
    ImGui::TextDisabled("Quick Reference for Function Keys and Global Keyboard Shortcuts");
    ImGui::Separator();
    ImGui::Spacing();

    struct KeyEntry {
      const char* key;
      const char* name;
      const char* desc;
    };

    static const KeyEntry entries[] = {
      {"F1", "Help / Shortcuts", "Open this Keyboard Shortcuts cheat sheet"},
      {"F5", "Run Script", "Execute entire editor script in Command Window"},
      {"F9", "Evaluate Selection", "Evaluate highlighted text or current line in terminal"},
      {"F10", "Toggle Plot", "Toggle between 2D Figure and 3D View windows"},
      {"F12", "Toggle Breakpoint", "Set or remove visual breakpoint on current line"},
      {"Ctrl+N", "New Script", "Clear editor buffer and start fresh script"},
      {"Ctrl+O", "Open Script", "Open a script file from disk"},
      {"Ctrl+S", "Save Script", "Save current script file to disk"},
      {"Ctrl+Shift+S", "Save As", "Save script under a new filename/path"},
      {"Ctrl+W", "Close File", "Close active script buffer in editor"},
      {"Ctrl+L", "Clear Screen", "Clear Command Window buffer (clc)"},
      {"Ctrl+Enter", "Run Line", "Execute current line or selection in terminal"},
      {"Ctrl+,", "Preferences", "Open Preferences & Settings dialog"},
      {"Ctrl+Shift+D", "Toggle Dark Mode", "Switch between Dark and Light color themes"},
      {"Ctrl+Shift+G", "Toggle Grid", "Toggle 2D/3D visualization grid lines"},
      {"Ctrl+Shift+L", "Reset Layout", "Restore default docking window layout"},
      {"Ctrl+=", "Zoom In Text", "Increase application font size"},
      {"Ctrl+-", "Zoom Out Text", "Decrease application font size"}
    };

    float tableHeight = ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing() - 10.0f;
    if (tableHeight < 120.0f) tableHeight = 120.0f;

    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX;
    if (ImGui::BeginTable("HelpTable", 3, flags, ImVec2(0, tableHeight))) {
      ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthFixed, 105.0f);
      ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 135.0f);
      ImGui::TableSetupColumn("Description", ImGuiTableColumnFlags_WidthStretch, 180.0f);
      ImGui::TableHeadersRow();

      for (const auto& e : entries) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextColored(ImVec4(0.3f, 0.75f, 1.0f, 1.0f), "%s", e.key);
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(e.name);
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(e.desc);
      }
      ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button("Close (Esc)", ImVec2(100, 0))) {
      showHelpModal_ = false;
    }
  }
  ImGui::End();
}

void App::drawDockspace() {
  ImGuiViewport* viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->WorkPos);
  ImGui::SetNextWindowSize(viewport->WorkSize);
  ImGui::SetNextWindowViewport(viewport->ID);

  ImGuiWindowFlags host_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
                                ImGuiWindowFlags_MenuBar;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

  ImGui::Begin("OpenMatDockSpaceHost", nullptr, host_flags);
  ImGui::PopStyleVar(3);

  drawToolstrip();

  ImGuiID dockspace_id = ImGui::GetID("OpenMatDockSpace");
  ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

  if (firstLayout_) {
    firstLayout_ = false;
    ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockspace_id);
    if (!node || !node->IsSplitNode()) {
      ImGui::DockBuilderRemoveNode(dockspace_id);
      ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
      ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

      ImGuiID left, mid, right, midTop, midBot, rightTop, rightBot;
      ImGui::DockBuilderSplitNode(dockspace_id, ImGuiDir_Left, 0.18f, &left, &mid);
      ImGui::DockBuilderSplitNode(mid, ImGuiDir_Right, 0.25f, &right, &mid);
      ImGui::DockBuilderSplitNode(mid, ImGuiDir_Up, 0.58f, &midTop, &midBot);
      ImGui::DockBuilderSplitNode(right, ImGuiDir_Up, 0.60f, &rightTop, &rightBot);

      ImGui::DockBuilderDockWindow("Current Folder", left);
      ImGui::DockBuilderDockWindow("OpenMatEditor", midTop);
      ImGui::DockBuilderDockWindow("Figure 1 (2D Plot)", midTop);
      ImGui::DockBuilderDockWindow("Figure 2 (3D View)", midTop);
      ImGui::DockBuilderDockWindow("Command Window", midBot);
      ImGui::DockBuilderDockWindow("Workspace", rightTop);
      ImGui::DockBuilderDockWindow("Command History", rightBot);
      ImGui::DockBuilderFinish(dockspace_id);
    }
  }

  ImGui::End();
}

void App::drawToolstrip() {
  if (ImGui::BeginMenuBar()) {
    if (ImGui::BeginMenu("FILE")) {
      if (ImGui::MenuItem("New Script", "Ctrl+N")) {
        actionNewFile();
      }
      if (ImGui::MenuItem("Open File...", "Ctrl+O")) {
        actionOpenFile();
      }
      if (ImGui::MenuItem("Open Folder...")) {
        actionOpenFolder();
      }
      if (ImGui::MenuItem("Save", "Ctrl+S", false, editor_.hasFileOpen())) {
        actionSaveFile();
      }
      if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S", false, editor_.hasFileOpen())) {
        actionSaveAsFile("");
      }
      if (ImGui::MenuItem("Close File", "Ctrl+W", false, editor_.hasFileOpen())) {
        actionCloseFile();
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Preferences & Settings...", "Ctrl+,")) {
        showSettings_ = true;
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("EDIT")) {
      if (ImGui::MenuItem("Undo", "Ctrl+Z", false, editor_.hasFileOpen() && editor_.canUndo())) {
        editor_.undo();
      }
      if (ImGui::MenuItem("Redo", "Ctrl+Y", false, editor_.hasFileOpen() && editor_.canRedo())) {
        editor_.redo();
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Cut", "Ctrl+X", false, editor_.hasFileOpen() && editor_.hasSelection())) {
        editor_.cut();
      }
      if (ImGui::MenuItem("Copy", "Ctrl+C", false, editor_.hasFileOpen() && editor_.hasSelection())) {
        editor_.copy();
      }
      if (ImGui::MenuItem("Paste", "Ctrl+V", false, editor_.hasFileOpen())) {
        editor_.paste();
      }
      if (ImGui::MenuItem("Select All", "Ctrl+A", false, editor_.hasFileOpen())) {
        editor_.selectAll();
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Clear Command Window", "Ctrl+L")) {
        terminal_.clear();
      }
      if (ImGui::MenuItem("Clear Workspace (clear)")) {
        session_.clear();
        terminal_.printOutput("Workspace cleared.\n");
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("EDITOR")) {
      if (ImGui::MenuItem("Run Script", "F5", false, editor_.hasFileOpen())) {
        executeEditorCode();
      }
      if (ImGui::MenuItem("Evaluate Selection", "F9")) {
        executeSelectedCode();
      }
      if (ImGui::MenuItem("Toggle Breakpoint", "F12", false, editor_.hasFileOpen())) {
        editor_.toggleBreakpointAtCursor();
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("PLOTS")) {
      bool isHold = session_.isHoldOn();
      if (ImGui::MenuItem("Retain Plots (hold on)", nullptr, isHold)) {
        bool newHold = !isHold;
        session_.setHoldOn(newHold);
        plot2d_.holdState = newHold;
        plot3d_.holdState = newHold;
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Figure 1 (2D Plot)", nullptr, figure2dOpen_)) {
        figure2dOpen_ = !figure2dOpen_;
      }
      if (ImGui::MenuItem("Figure 2 (3D View)", nullptr, figure3dOpen_)) {
        figure3dOpen_ = !figure3dOpen_;
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Separate Figure 1 to Window", nullptr, false, figure2dOpen_)) {
        plot2d_.separateToWindow();
      }
      if (ImGui::MenuItem("Separate Figure 2 to Window", nullptr, false, figure3dOpen_)) {
        plot3d_.separateToWindow();
      }
      if (ImGui::MenuItem("Dock All Figures into Main")) {
        plot2d_.dockToMain();
        plot3d_.dockToMain();
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Clear All Plots (clf)")) {
        plot2d_.clear();
        plot3d_.clearCurves();
        plot3d_.clearVectors();
        plot3d_.clearSurface();
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("VIEW")) {
      bool isDark = (settings_.currentTheme() == UITheme::DarkMode);
      if (ImGui::MenuItem("Dark Theme", "Ctrl+Shift+D", isDark)) {
        settings_.applyTheme(isDark ? UITheme::MatlabLight : UITheme::DarkMode, &editor_, &plot2d_, &plot3d_);
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Reset Desktop Layout", "Ctrl+Shift+L")) {
        firstLayout_ = true;
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("HELP")) {
      if (ImGui::MenuItem("Keyboard Shortcuts", "F1")) {
        showHelpModal_ = true;
      }
      if (ImGui::MenuItem("Command Directory (help)")) {
        executeCommandLine("help");
      }
      ImGui::Separator();
      if (ImGui::MenuItem("About OpenMat")) {
        terminal_.printOutput(std::string("OpenMat ") + std::string(openmat::version()) + " - High-Performance C++20 Technical Computing Engine\n");
      }
      ImGui::EndMenu();
    }

    // Right-aligned hardware status (only rendered if horizontal space is available without overlapping)
    float currentX = ImGui::GetCursorPosX();
    float totalWidth = ImGui::GetWindowWidth();
    float statusWidth = 320.0f;
    if (totalWidth > currentX + statusWidth + 15.0f) {
      ImGui::SameLine(totalWidth - statusWidth);
      auto dev = backend::getDeviceInfo();
      if (dev.isDiscrete) {
        ImGui::TextColored(ImVec4(0.2f, 0.85f, 0.3f, 1.0f), "[dGPU] %s", dev.deviceName.c_str());
        if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip("%s\nDevice Class: Discrete GPU (dGPU)\nDedicated VRAM: %zu MB\nShared Memory: %zu MB\nOpenGL Renderer: %s\nCompute Backend: %s",
                            dev.deviceName.c_str(),
                            dev.totalMemoryBytes / (1024 * 1024),
                            dev.sharedMemoryBytes / (1024 * 1024),
                            dev.renderRenderer.c_str(),
                            dev.driverType.c_str());
        }
      } else if (dev.gpuClass == backend::GpuClass::INTEGRATED_GPU) {
        ImGui::TextColored(ImVec4(0.9f, 0.7f, 0.2f, 1.0f), "[iGPU] %s", dev.deviceName.c_str());
        if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip("%s (Integrated GPU)\nComputation: Host CPU Fallback (Eigen SIMD)", dev.deviceName.c_str());
        }
      } else {
        ImGui::TextDisabled("[CPU Mode] Host CPU (SIMD)");
        if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip("CPU Fallback Mode: Eigen 3.4 / C++20 SIMD");
        }
      }
    }

    ImGui::EndMenuBar();
  }
}

void App::drawWorkspace() {
  ImGui::Begin("Workspace");

  auto vars = session_.getWorkspaceVariables();

  ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                          ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                          ImGuiTableFlags_ScrollX;

  if (ImGui::BeginTable("WorkspaceTable", 5, flags)) {
    ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 75.0f);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 120.0f);
    ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 65.0f);
    ImGui::TableSetupColumn("Class", ImGuiTableColumnFlags_WidthFixed, 65.0f);
    ImGui::TableSetupColumn("Device", ImGuiTableColumnFlags_WidthFixed, 55.0f);
    ImGui::TableHeadersRow();

    for (const auto& v : vars) {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(v.name.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(v.valueStr.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(v.sizeStr.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(v.classStr.c_str());
      ImGui::TableNextColumn();
      if (v.deviceStr == "GPU" || v.deviceStr == "dGPU") {
        ImGui::TextColored(ImVec4(0.2f, 0.85f, 0.3f, 1.0f), "%s", v.deviceStr.c_str());
      } else {
        ImGui::TextUnformatted(v.deviceStr.c_str());
      }
    }

    ImGui::EndTable();
  }

  ImGui::End();
}

void App::changeCurrentFolder(const std::filesystem::path& newPath) {
  std::error_code ec;
  if (std::filesystem::exists(newPath, ec) && std::filesystem::is_directory(newPath, ec)) {
    currentFolder_ = std::filesystem::canonical(newPath, ec);
    std::filesystem::current_path(currentFolder_, ec);
    std::string s = currentFolder_.string();
#ifdef _WIN32
    strncpy_s(folderPathInputBuf_, s.c_str(), sizeof(folderPathInputBuf_) - 1);
#else
    strncpy(folderPathInputBuf_, s.c_str(), sizeof(folderPathInputBuf_) - 1);
#endif
    session_.eval("cd('" + s + "');");
    terminal_.printOutput("Current folder changed to: " + s + "\n");
  }
}

void App::actionOpenFolder() {
  std::string chosen = openNativeFolderDialog("Select Working Folder", currentFolder_.string());
  if (!chosen.empty()) {
    changeCurrentFolder(chosen);
  }
}

void App::actionNewFile() {
  if (editor_.isModified()) {
    pendingAction_ = PendingAction::NewFile;
    showCloseConfirmModal_ = true;
  } else {
    editor_.newFile();
    terminal_.printOutput("New script created.\n");
  }
}

void App::actionOpenFile(const std::string& path) {
  if (path.empty()) {
    std::string chosen = openNativeFileDialog("Open MATLAB File", currentFolder_.string());
    if (chosen.empty()) {
      return; // Cancelled
    }
    actionOpenFile(chosen);
    return;
  }
  if (editor_.isModified()) {
    pendingAction_ = PendingAction::OpenFile;
    pendingOpenPath_ = path;
    showCloseConfirmModal_ = true;
  } else {
    if (editor_.loadFromFile(path)) {
      terminal_.printOutput("Opened: " + path + "\n");
    } else {
      terminal_.printOutput("Error: Could not open file '" + path + "'.\n", true);
    }
  }
}

void App::actionSaveFile() {
  if (!editor_.hasFileOpen()) return;

  if (editor_.isUntitled()) {
    std::string initialName = std::filesystem::path(editor_.getFilePath()).filename().string();
    if (initialName.empty() || initialName == "untitled.m") initialName = "untitled.m";
    std::string chosen = saveNativeFileDialog("Save Script As", currentFolder_.string(), initialName);
    if (!chosen.empty()) {
      actionSaveAsFile(chosen);
    }
    return;
  }

  // Requirement: Save only when there is modification! If no modification, then no need to save.
  if (!editor_.isModified()) {
    terminal_.printOutput("File is unmodified: " + editor_.getFilePath() + " (no save needed).\n");
    return;
  }

  if (editor_.saveToFile()) {
    terminal_.printOutput("Saved: " + editor_.getFilePath() + "\n");
  } else {
    terminal_.printOutput("Error: Could not save file '" + editor_.getFilePath() + "'.\n", true);
  }
}

void App::actionSaveAsFile(const std::string& path) {
  if (path.empty()) {
    std::string initialName = std::filesystem::path(editor_.getFilePath()).filename().string();
    if (initialName.empty()) initialName = "untitled.m";
    std::string chosen = saveNativeFileDialog("Save Script As", currentFolder_.string(), initialName);
    if (chosen.empty()) return; // Cancelled
    actionSaveAsFile(chosen);
    return;
  }
  std::filesystem::path p(path);
  if (!p.is_absolute()) {
    p = currentFolder_ / p;
  }
  if (p.extension() != ".m") {
    p += ".m";
  }
  if (editor_.saveToFile(p.string(), true)) {
    terminal_.printOutput("Saved as: " + p.string() + "\n");
    showSaveAsModal_ = false;
  } else {
    terminal_.printOutput("Error: Could not save file '" + p.string() + "'.\n", true);
  }
}

void App::actionCloseFile() {
  if (editor_.isModified()) {
    pendingAction_ = PendingAction::CloseFile;
    showCloseConfirmModal_ = true;
  } else {
    editor_.clear();
    terminal_.printOutput("File closed.\n");
  }
}

void App::executePendingAction() {
  switch (pendingAction_) {
    case PendingAction::NewFile:
      editor_.newFile();
      terminal_.printOutput("New script created.\n");
      break;
    case PendingAction::OpenFile:
      if (!pendingOpenPath_.empty()) {
        if (editor_.loadFromFile(pendingOpenPath_)) {
          terminal_.printOutput("Opened: " + pendingOpenPath_ + "\n");
        } else {
          terminal_.printOutput("Error: Could not open file '" + pendingOpenPath_ + "'.\n", true);
        }
        pendingOpenPath_.clear();
      }
      break;
    case PendingAction::CloseFile:
      editor_.clear();
      terminal_.printOutput("File closed.\n");
      break;
    default:
      break;
  }
  pendingAction_ = PendingAction::None;
}

void App::drawOpenFileModal() {
  ImGui::SetNextWindowSize(ImVec2(600, 420), ImGuiCond_FirstUseEver);
  ImGui::SetNextWindowSizeConstraints(ImVec2(400.0f, 300.0f), ImVec2(1920.0f, 1080.0f));
  if (ImGui::Begin("Open Script File (Ctrl+O)", &showOpenFileModal_, ImGuiWindowFlags_NoCollapse)) {
    ImGui::TextDisabled("Location: %s", currentFolder_.string().c_str());
    ImGui::Spacing();

    // Filter box
    ImGui::SetNextItemWidth(250.0f);
    ImGui::InputTextWithHint("##OpenFilter", "Filter files (*.m)...", openFileFilterBuf_, sizeof(openFileFilterBuf_));
    ImGui::SameLine();
    if (ImGui::Button("Clear##OpenFilter")) {
      openFileFilterBuf_[0] = '\0';
    }

    ImGui::Spacing();
    float listHeight = ImGui::GetContentRegionAvail().y - 75.0f;
    if (listHeight < 120.0f) listHeight = 120.0f;

    std::string filter = openFileFilterBuf_;
    for (auto& c : filter) c = static_cast<char>(std::tolower(c));

    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("OpenFileTable", 3, flags, ImVec2(0, listHeight))) {
      ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 200.0f);
      ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 65.0f);
      ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 75.0f);
      ImGui::TableHeadersRow();

      std::error_code ec;
      for (const auto& entry : std::filesystem::directory_iterator(currentFolder_, ec)) {
        if (entry.is_directory(ec)) continue;
        std::string filename = entry.path().filename().string();
        std::string lowerName = filename;
        for (auto& c : lowerName) c = static_cast<char>(std::tolower(c));

        if (!filter.empty() && lowerName.find(filter) == std::string::npos) {
          continue;
        }

        bool isM = entry.path().extension() == ".m";
        bool isSelected = (openFileSelectedPath_ == entry.path().string());

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Selectable(filename.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns)) {
          openFileSelectedPath_ = entry.path().string();
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
          actionOpenFile(entry.path().string());
          showOpenFileModal_ = false;
        }

        ImGui::TableNextColumn();
        if (isM) {
          ImGui::TextColored(ImVec4(0.3f, 0.8f, 1.0f, 1.0f), "MATLAB");
        } else {
          ImGui::TextUnformatted(entry.path().extension().string().c_str());
        }

        ImGui::TableNextColumn();
        auto sz = entry.file_size(ec);
        if (!ec) {
          if (sz < 1024) ImGui::Text("%zu B", (size_t)sz);
          else if (sz < 1024 * 1024) ImGui::Text("%.1f KB", sz / 1024.0);
          else ImGui::Text("%.1f MB", sz / (1024.0 * 1024.0));
        } else {
          ImGui::TextUnformatted("-");
        }
      }
      ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    std::string displayName = std::filesystem::path(openFileSelectedPath_).filename().string();
    ImGui::Text("Selected: %s", displayName.empty() ? "(None)" : displayName.c_str());
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 170.0f);

    if (ImGui::Button("Open", ImVec2(80, 0)) && !openFileSelectedPath_.empty()) {
      actionOpenFile(openFileSelectedPath_);
      showOpenFileModal_ = false;
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(80, 0))) {
      showOpenFileModal_ = false;
    }
  }
  ImGui::End();
}

void App::drawSaveAsModal() {
  ImGui::SetNextWindowSize(ImVec2(480, 220), ImGuiCond_FirstUseEver);
  if (ImGui::Begin("Save Script As (Ctrl+Shift+S)", &showSaveAsModal_, ImGuiWindowFlags_NoCollapse)) {
    ImGui::TextDisabled("Folder: %s", currentFolder_.string().c_str());
    ImGui::Spacing();
    ImGui::TextUnformatted("File Name:");
    ImGui::SetNextItemWidth(-1.0f);
    bool enterPressed = ImGui::InputText("##SaveAsName", saveAsFilenameBuf_, sizeof(saveAsFilenameBuf_), ImGuiInputTextFlags_EnterReturnsTrue);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Save", ImVec2(100, 0)) || enterPressed) {
      if (strlen(saveAsFilenameBuf_) > 0) {
        actionSaveAsFile(saveAsFilenameBuf_);
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(100, 0))) {
      showSaveAsModal_ = false;
    }
  }
  ImGui::End();
}

void App::drawCloseConfirmModal() {
  ImGui::SetNextWindowSize(ImVec2(460, 180), ImGuiCond_FirstUseEver);
  if (ImGui::Begin("Unsaved Changes###CloseConfirmModal", &showCloseConfirmModal_, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextWrapped("The script '%s' has unsaved changes.\nDo you want to save before proceeding?", editor_.getFilePath().c_str());
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Save and Continue", ImVec2(140, 0))) {
      if (editor_.isUntitled()) {
        showCloseConfirmModal_ = false;
        actionSaveFile();
        if (!editor_.isUntitled()) {
          executePendingAction();
        }
      } else {
        editor_.saveToFile();
        executePendingAction();
        showCloseConfirmModal_ = false;
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Don't Save", ImVec2(100, 0))) {
      executePendingAction();
      showCloseConfirmModal_ = false;
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(80, 0))) {
      pendingAction_ = PendingAction::None;
      showCloseConfirmModal_ = false;
    }
  }
  ImGui::End();
}

void App::drawNewFileModal() {
  ImGui::SetNextWindowSize(ImVec2(440, 190), ImGuiCond_FirstUseEver);
  if (ImGui::Begin("Create New Script File", &showNewFileModal_, ImGuiWindowFlags_NoCollapse)) {
    ImGui::TextDisabled("Location: %s", currentFolder_.string().c_str());
    ImGui::Spacing();
    ImGui::TextUnformatted("Script Name (*.m):");
    ImGui::SetNextItemWidth(-1.0f);
    bool enter = ImGui::InputText("##NewFileName", newFileNameBuf_, sizeof(newFileNameBuf_), ImGuiInputTextFlags_EnterReturnsTrue);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Create & Open", ImVec2(120, 0)) || enter) {
      if (strlen(newFileNameBuf_) > 0) {
        std::filesystem::path p = currentFolder_ / newFileNameBuf_;
        if (p.extension() != ".m") p += ".m";
        std::ofstream f(p);
        if (f.is_open()) {
          f << "% " << p.filename().string() << "\n% Created with OpenMat\n\n";
          f.close();
          actionOpenFile(p.string());
          showNewFileModal_ = false;
        } else {
          terminal_.printOutput("Error: Could not create file " + p.string() + "\n", true);
        }
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(80, 0))) {
      showNewFileModal_ = false;
    }
  }
  ImGui::End();
}

void App::drawNewFolderModal() {
  ImGui::SetNextWindowSize(ImVec2(440, 190), ImGuiCond_FirstUseEver);
  if (ImGui::Begin("Create New Folder", &showNewFolderModal_, ImGuiWindowFlags_NoCollapse)) {
    ImGui::TextDisabled("Location: %s", currentFolder_.string().c_str());
    ImGui::Spacing();
    ImGui::TextUnformatted("Folder Name:");
    ImGui::SetNextItemWidth(-1.0f);
    bool enter = ImGui::InputText("##NewFolderName", newFolderNameBuf_, sizeof(newFolderNameBuf_), ImGuiInputTextFlags_EnterReturnsTrue);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Create Folder", ImVec2(120, 0)) || enter) {
      if (strlen(newFolderNameBuf_) > 0) {
        std::error_code ec;
        std::filesystem::path p = currentFolder_ / newFolderNameBuf_;
        if (std::filesystem::create_directories(p, ec)) {
          terminal_.printOutput("Created directory: " + p.string() + "\n");
          showNewFolderModal_ = false;
        } else {
          terminal_.printOutput("Error: Could not create directory " + p.string() + "\n", true);
        }
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(80, 0))) {
      showNewFolderModal_ = false;
    }
  }
  ImGui::End();
}

void App::drawRenameModal() {
  ImGui::SetNextWindowSize(ImVec2(440, 190), ImGuiCond_FirstUseEver);
  if (ImGui::Begin("Rename Item", &showRenameModal_, ImGuiWindowFlags_NoCollapse)) {
    ImGui::TextDisabled("Renaming: %s", std::filesystem::path(targetItemPath_).filename().string().c_str());
    ImGui::Spacing();
    ImGui::TextUnformatted("New Name:");
    ImGui::SetNextItemWidth(-1.0f);
    bool enter = ImGui::InputText("##RenameTarget", renameTargetBuf_, sizeof(renameTargetBuf_), ImGuiInputTextFlags_EnterReturnsTrue);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Rename", ImVec2(100, 0)) || enter) {
      if (strlen(renameTargetBuf_) > 0) {
        std::error_code ec;
        std::filesystem::path oldP(targetItemPath_);
        std::filesystem::path newP = oldP.parent_path() / renameTargetBuf_;
        std::filesystem::rename(oldP, newP, ec);
        if (!ec) {
          terminal_.printOutput("Renamed to: " + newP.string() + "\n");
          showRenameModal_ = false;
        } else {
          terminal_.printOutput("Error renaming: " + ec.message() + "\n", true);
        }
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(80, 0))) {
      showRenameModal_ = false;
    }
  }
  ImGui::End();
}

void App::drawDeleteConfirmModal() {
  ImGui::SetNextWindowSize(ImVec2(440, 170), ImGuiCond_FirstUseEver);
  if (ImGui::Begin("Delete Confirmation", &showDeleteConfirmModal_, ImGuiWindowFlags_NoCollapse)) {
    ImGui::TextWrapped("Are you sure you want to permanently delete:\n'%s'?", targetItemPath_.c_str());
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Yes, Delete", ImVec2(110, 0))) {
      std::error_code ec;
      std::filesystem::remove_all(targetItemPath_, ec);
      if (!ec) {
        terminal_.printOutput("Deleted: " + targetItemPath_ + "\n");
        showDeleteConfirmModal_ = false;
      } else {
        terminal_.printOutput("Error deleting: " + ec.message() + "\n", true);
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(80, 0))) {
      showDeleteConfirmModal_ = false;
    }
  }
  ImGui::End();
}

void App::drawCurrentFolder() {
  ImGui::Begin("Current Folder");

  namespace fs = std::filesystem;
  std::error_code ec;

  auto responsiveSameLine = [](float nextItemWidth) {
    if (ImGui::GetContentRegionAvail().x >= nextItemWidth + ImGui::GetStyle().ItemSpacing.x + 4.0f) {
      ImGui::SameLine();
    }
  };

  // 1. Navigation / Address Bar
  float goBtnWidth = 36.0f;
  float browseBtnWidth = 68.0f;
  ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - goBtnWidth - browseBtnWidth - ImGui::GetStyle().ItemSpacing.x * 2.0f);
  bool enterNav = ImGui::InputText("##FolderPathBar", folderPathInputBuf_, sizeof(folderPathInputBuf_), ImGuiInputTextFlags_EnterReturnsTrue);
  ImGui::SameLine();
  bool clickGo = ImGui::Button("Go", ImVec2(goBtnWidth, 0));
  ImGui::SameLine();
  bool clickBrowse = ImGui::Button("Browse...", ImVec2(browseBtnWidth, 0));
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Open native OS folder picker");
  }

  if (enterNav || clickGo) {
    fs::path p(folderPathInputBuf_);
    changeCurrentFolder(p);
  }
  if (clickBrowse) {
    actionOpenFolder();
  }

  // 2. Folder Quick Action Toolbar
  if (ImGui::Button("Up [..]")) {
    if (currentFolder_.has_parent_path() && currentFolder_ != currentFolder_.root_path()) {
      changeCurrentFolder(currentFolder_.parent_path());
    }
  }
  responsiveSameLine(70.0f);
  if (ImGui::Button("Refresh")) {
    // Re-enumerates below
  }
  responsiveSameLine(85.0f);
  if (ImGui::Button("+ File")) {
    showNewFileModal_ = true;
  }
  responsiveSameLine(95.0f);
  if (ImGui::Button("+ Folder")) {
    showNewFolderModal_ = true;
  }

  // 3. Search Filter Bar
  ImGui::SetNextItemWidth(-1.0f);
  ImGui::InputTextWithHint("##FolderFilter", "Search folder...", folderFilterBuf_, sizeof(folderFilterBuf_));

  ImGui::Separator();

  // 4. File and Directory Listing Table
  std::string filterStr = folderFilterBuf_;
  for (auto& c : filterStr) c = static_cast<char>(std::tolower(c));

  struct FolderItem {
    std::string name;
    std::string fullPath;
    bool isDir = false;
    size_t size = 0;
    std::string type;
    std::string modifiedTime;
  };

  std::vector<FolderItem> items;

  // Add ".." entry if current folder has parent
  if (currentFolder_.has_parent_path() && currentFolder_ != currentFolder_.root_path()) {
    FolderItem up;
    up.name = "..";
    up.fullPath = currentFolder_.parent_path().string();
    up.isDir = true;
    up.type = "Parent Folder";
    up.modifiedTime = "-";
    items.push_back(up);
  }

  for (const auto& entry : fs::directory_iterator(currentFolder_, fs::directory_options::skip_permission_denied, ec)) {
    std::string fn = entry.path().filename().string();
    std::string lowerFn = fn;
    for (auto& c : lowerFn) c = static_cast<char>(std::tolower(c));

    if (!filterStr.empty() && lowerFn.find(filterStr) == std::string::npos) {
      continue;
    }

    FolderItem item;
    item.name = fn;
    item.fullPath = entry.path().string();
    item.isDir = entry.is_directory(ec);

    if (item.isDir) {
      item.type = "Folder";
      item.size = 0;
    } else {
      std::string ext = entry.path().extension().string();
      for (auto& c : ext) c = static_cast<char>(std::tolower(c));
      if (ext == ".m") item.type = "MATLAB";
      else if (ext == ".mat") item.type = "MAT Data";
      else if (ext == ".txt") item.type = "Text";
      else if (ext == ".csv") item.type = "CSV Data";
      else item.type = ext.empty() ? "File" : ext;

      item.size = (size_t)entry.file_size(ec);
    }

    // Last write time
    auto ftime = entry.last_write_time(ec);
    if (!ec) {
      auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
          ftime - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
      std::time_t tt = std::chrono::system_clock::to_time_t(sctp);
      std::tm tmBuf;
#ifdef _WIN32
      localtime_s(&tmBuf, &tt);
#else
      localtime_r(&tt, &tmBuf);
#endif
      char timeStr[32];
      std::strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M", &tmBuf);
      item.modifiedTime = timeStr;
    } else {
      item.modifiedTime = "-";
    }

    items.push_back(item);
  }

  // Sort items: ".." first, then directories, then files alphabetically
  std::sort(items.begin(), items.end(), [](const FolderItem& a, const FolderItem& b) {
    if (a.name == "..") return true;
    if (b.name == "..") return false;
    if (a.isDir != b.isDir) return a.isDir > b.isDir;
    return a.name < b.name;
  });

  ImGuiTableFlags tblFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                             ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY;

  if (ImGui::BeginTable("FolderViewTable", 4, tblFlags)) {
    ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 140.0f);
    ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 65.0f);
    ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn("Modified", ImGuiTableColumnFlags_WidthFixed, 105.0f);
    ImGui::TableHeadersRow();

    for (size_t i = 0; i < items.size(); ++i) {
      const auto& it = items[i];
      ImGui::TableNextRow();
      ImGui::TableNextColumn();

      std::string label = (it.isDir ? "[DIR] " : "      ") + it.name;
      bool isSelected = (!it.isDir && editor_.hasFileOpen() && editor_.getFilePath() == it.fullPath);

      std::string rowId = it.name + "##row" + std::to_string(i);
      if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
        if (it.isDir) {
          if (ImGui::IsMouseDoubleClicked(0)) {
            changeCurrentFolder(it.fullPath);
          }
        } else {
          // Load file into Editor when clicked
          actionOpenFile(it.fullPath);
        }
      }

      // Context Menu on Right Click
      std::string popupId = "ItemContext##" + std::to_string(i);
      if (ImGui::BeginPopupContextItem(popupId.c_str())) {
        if (it.isDir) {
          if (ImGui::MenuItem("Open / Enter Folder")) {
            currentFolder_ = fs::canonical(it.fullPath, ec);
            fs::current_path(currentFolder_, ec);
            std::string s = currentFolder_.string();
#ifdef _WIN32
            strncpy_s(folderPathInputBuf_, s.c_str(), sizeof(folderPathInputBuf_) - 1);
#else
            strncpy(folderPathInputBuf_, s.c_str(), sizeof(folderPathInputBuf_) - 1);
#endif
            session_.eval("cd('" + s + "');");
          }
        } else {
          if (ImGui::MenuItem("Open in Editor")) {
            actionOpenFile(it.fullPath);
          }
          if (it.type == "MATLAB") {
            if (ImGui::MenuItem("Run Script")) {
              session_.eval("run('" + it.fullPath + "');");
            }
          }
        }
        if (it.name != "..") {
          ImGui::Separator();
          if (ImGui::MenuItem("Rename...")) {
            targetItemPath_ = it.fullPath;
            std::string leaf = fs::path(it.fullPath).filename().string();
#ifdef _WIN32
            strncpy_s(renameTargetBuf_, leaf.c_str(), sizeof(renameTargetBuf_) - 1);
#else
            strncpy(renameTargetBuf_, leaf.c_str(), sizeof(renameTargetBuf_) - 1);
#endif
            showRenameModal_ = true;
          }
          if (ImGui::MenuItem("Delete...")) {
            targetItemPath_ = it.fullPath;
            showDeleteConfirmModal_ = true;
          }
        }
        ImGui::EndPopup();
      }

      ImGui::TableNextColumn();
      if (it.isDir) {
        ImGui::TextColored(ImVec4(0.3f, 0.75f, 1.0f, 1.0f), "%s", it.type.c_str());
      } else if (it.type == "MATLAB") {
        ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.5f, 1.0f), "%s", it.type.c_str());
      } else {
        ImGui::TextUnformatted(it.type.c_str());
      }

      ImGui::TableNextColumn();
      if (it.isDir) {
        ImGui::TextDisabled("-");
      } else {
        if (it.size < 1024) ImGui::Text("%zu B", it.size);
        else if (it.size < 1024 * 1024) ImGui::Text("%.1f KB", it.size / 1024.0);
        else ImGui::Text("%.1f MB", it.size / (1024.0 * 1024.0));
      }

      ImGui::TableNextColumn();
      ImGui::TextUnformatted(it.modifiedTime.c_str());
    }

    ImGui::EndTable();
  }

  ImGui::End();
}

void App::drawHistory() {
  ImGui::Begin("Command History");

  const auto& hist = terminal_.history();
  for (int i = static_cast<int>(hist.size()) - 1; i >= 0; --i) {
    if (ImGui::Selectable(hist[i].c_str())) {
      executeCommandLine(hist[i]);
    }
  }

  ImGui::End();
}

void App::executeCommandLine(const std::string& line) {
  if (line.empty()) return;

  // Check for saveas(...) or exportgraphics(...)
  std::string trimmed = line;
  trimmed.erase(0, trimmed.find_first_not_of(" \t\r\n"));
  if (trimmed.starts_with("saveas(") || trimmed.starts_with("exportgraphics(")) {
    size_t q1 = trimmed.find_first_of("'\"");
    size_t q2 = (q1 != std::string::npos) ? trimmed.find_first_of("'\"", q1 + 1) : std::string::npos;
    if (q1 != std::string::npos && q2 != std::string::npos) {
      std::string fname = trimmed.substr(q1 + 1, q2 - q1 - 1);
      std::string lower = fname;
      std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
      if (lower.ends_with(".avi")) {
        if (figure3dOpen_) {
          plot3d_.startTurntableRecording(fname, 120, 30);
          terminal_.printOutput("Generating 3D turntable video to '" + fname + "' (120 frames)...\n");
        } else {
          plot2d_.startSweepAnimation(fname, 120, 30);
          figure2dOpen_ = true;
          terminal_.printOutput("Generating 2D sweep video to '" + fname + "' (120 frames)...\n");
        }
      } else {
        if (figure3dOpen_) {
          plot3d_.saveImage(fname);
          terminal_.printOutput("Saved 3D graph image to '" + fname + "'\n");
        } else {
          plot2d_.saveImage(fname);
          figure2dOpen_ = true;
          terminal_.printOutput("Saved 2D graph image to '" + fname + "'\n");
        }
      }
      return;
    }
  }

  auto res = session_.eval(line);
  plot2d_.holdState = session_.isHoldOn();
  plot3d_.holdState = session_.isHoldOn();
  if (!res.output.empty() && !res.suppressed) {
    terminal_.printOutput(res.output, !res.ok);
  }
}

void App::executeEditorCode() {
  if (!editor_.hasFileOpen()) {
    terminal_.printOutput("Error: No script is currently open in the Editor.\n", true);
    return;
  }
  std::string code = editor_.getText();
  if (code.empty()) return;

  terminal_.printOutput(">> run('" + editor_.getFilePath() + "')\n");
  std::istringstream stream(code);
  std::string line;
  while (std::getline(stream, line)) {
    if (line.empty() || line[0] == '%') continue;
    auto res = session_.eval(line);
    if (!res.ok) {
      terminal_.printOutput(res.output, true);
      break;
    }
    if (!res.suppressed && !res.output.empty()) {
      terminal_.printOutput(res.output, false);
    }
  }
  plot2d_.holdState = session_.isHoldOn();
  plot3d_.holdState = session_.isHoldOn();
}

void App::executeSelectedCode() {
  std::string code = editor_.hasSelection() ? editor_.getSelectedText() : editor_.getCurrentLineText();
  code = trim(code);
  if (code.empty()) return;

  terminal_.printOutput(">> " + code + "\n");
  auto res = session_.eval(code);
  if (!res.output.empty() && !res.suppressed) {
    terminal_.printOutput(res.output, !res.ok);
  }
}

} // namespace openmat::ide
