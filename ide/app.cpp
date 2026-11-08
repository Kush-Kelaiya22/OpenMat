#include "app.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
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
    editor_.clear();
  }

  // Ctrl+S: Save Script
  if (ctrl && !shift && ImGui::IsKeyPressed(ImGuiKey_S, false)) {
    if (editor_.saveToFile()) {
      terminal_.printOutput("Saved: " + editor_.getFilePath() + "\n");
    } else {
      terminal_.printOutput("Error: Could not save file.\n", true);
    }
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
    plot2d_.render("Figure 1 (2D Plot)", &figure2dOpen_);
  }
  if (figure3dOpen_) {
    plot3d_.render("Figure 2 (3D View)", &figure3dOpen_);
  }

  // Preferences & Settings Dialog
  if (showSettings_) {
    settings_.render(&showSettings_, fontManager_, editor_, plot2d_, plot3d_);
  }

  // Help & Shortcuts Modal
  if (showHelpModal_) {
    drawHelpModal();
  }
}

void App::drawHelpModal() {
  ImGui::SetNextWindowSize(ImVec2(560, 480), ImGuiCond_FirstUseEver);
  ImGui::SetNextWindowSizeConstraints(ImVec2(380.0f, 280.0f), ImVec2(1920.0f, 1080.0f));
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
      {"Ctrl+S", "Save Script", "Save current script file to disk"},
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
    if (ImGui::BeginMenu("HOME")) {
      if (ImGui::MenuItem("New Script", "Ctrl+N")) {
        editor_.clear();
      }
      if (ImGui::MenuItem("Save Script", "Ctrl+S")) {
        if (editor_.saveToFile()) {
          terminal_.printOutput("Saved: " + editor_.getFilePath() + "\n");
        }
      }
      if (ImGui::MenuItem("Clear Workspace")) {
        session_.clear();
        terminal_.printOutput("Workspace cleared.\n");
      }
      if (ImGui::MenuItem("Clear Command Window", "Ctrl+L")) {
        terminal_.clear();
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Preferences & Settings...", "Ctrl+,")) {
        showSettings_ = true;
      }
      if (ImGui::MenuItem("Reset Desktop Layout", "Ctrl+Shift+L")) {
        firstLayout_ = true;
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("EDITOR")) {
      if (ImGui::MenuItem("Run Script", "F5")) {
        executeEditorCode();
      }
      if (ImGui::MenuItem("Evaluate Selection", "F9")) {
        executeSelectedCode();
      }
      if (ImGui::MenuItem("Toggle Breakpoint", "F12")) {
        editor_.toggleBreakpointAtCursor();
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Clear Code")) {
        editor_.clear();
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("PLOTS")) {
      if (ImGui::MenuItem("2D Plot Window")) {
        figure2dOpen_ = true;
      }
      if (ImGui::MenuItem("3D Surface (surf(peaks))")) {
        executeCommandLine("peaks");
      }
      if (ImGui::MenuItem("3D View Window")) {
        figure3dOpen_ = true;
      }
      if (ImGui::MenuItem("Toggle Active Figure", "F10")) {
        figure3dOpen_ = !figure3dOpen_;
        figure2dOpen_ = !figure3dOpen_;
      }
      if (ImGui::MenuItem("Add 3D Basis Vectors")) {
        plot3d_.addVector("X", 2.0f, 0.0f, 0.0f);
        plot3d_.addVector("Y", 0.0f, 2.0f, 0.0f);
        plot3d_.addVector("Z", 0.0f, 0.0f, 2.0f);
        figure3dOpen_ = true;
      }
      if (ImGui::MenuItem("Clear All Plots")) {
        plot2d_.clear();
        plot3d_.clearCurves();
        plot3d_.clearVectors();
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("VIEW")) {
      bool isDark = (settings_.currentTheme() == UITheme::DarkMode);
      if (ImGui::MenuItem("Dark Mode", "Ctrl+Shift+D", isDark)) {
        settings_.applyTheme(isDark ? UITheme::MatlabLight : UITheme::DarkMode, &editor_, &plot2d_, &plot3d_);
      }
      if (ImGui::MenuItem("Toggle 2D Grid", "Ctrl+Shift+G", plot2d_.showGrid)) {
        plot2d_.showGrid = !plot2d_.showGrid;
      }
      if (ImGui::MenuItem("Toggle 3D Grid", nullptr, plot3d_.showGrid)) {
        plot3d_.showGrid = !plot3d_.showGrid;
      }
      if (ImGui::MenuItem("Toggle 3D Box", nullptr, plot3d_.showBox)) {
        plot3d_.showBox = !plot3d_.showBox;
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

    // Direct Quick-action buttons in MenuBar
    if (ImGui::MenuItem(" Help (F1) ")) {
      showHelpModal_ = true;
    }
    if (ImGui::MenuItem(" Run (F5) ")) {
      executeEditorCode();
    }
    if (ImGui::MenuItem(" Eval (F9) ")) {
      executeSelectedCode();
    }

    // Right-aligned hardware status (only rendered if horizontal space is available without overlapping)
    float currentX = ImGui::GetCursorPosX();
    float totalWidth = ImGui::GetWindowWidth();
    float statusWidth = 270.0f;
    if (totalWidth > currentX + statusWidth + 15.0f) {
      ImGui::SameLine(totalWidth - statusWidth);
      auto dev = backend::getDeviceInfo();
      ImGui::TextDisabled("GPU: %s", dev.hasCuda ? dev.deviceName.c_str() : "CPU Mode");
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
      if (v.deviceStr == "GPU") {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "%s", v.deviceStr.c_str());
      } else {
        ImGui::TextUnformatted(v.deviceStr.c_str());
      }
    }

    ImGui::EndTable();
  }

  ImGui::End();
}

void App::drawCurrentFolder() {
  ImGui::Begin("Current Folder");

  namespace fs = std::filesystem;
  std::error_code ec;
  fs::path currentPath = fs::current_path(ec);

  ImGui::TextWrapped("Path: %s", currentPath.string().c_str());
  ImGui::Separator();

  for (const auto& entry : fs::directory_iterator(currentPath, ec)) {
    std::string filename = entry.path().filename().string();
    bool isDir = entry.is_directory();

    std::string label = (isDir ? "[DIR]  " : "       ") + filename;
    if (ImGui::Selectable(label.c_str())) {
      if (!isDir && entry.path().extension() == ".m") {
        editor_.loadFromFile(entry.path().string());
      }
    }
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

  auto res = session_.eval(line);
  if (!res.output.empty() && !res.suppressed) {
    terminal_.printOutput(res.output, !res.ok);
  }
}

void App::executeEditorCode() {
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
