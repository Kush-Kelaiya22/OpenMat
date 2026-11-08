#include "app.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include "imgui.h"
#include "imgui_internal.h"
#include "openmat/version.hpp"
#include "openmat/backend.hpp"

namespace openmat::ide {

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

void App::drawFrame() {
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
      ImGui::DockBuilderDockWindow("Editor", midTop);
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
      if (ImGui::MenuItem("Clear Workspace")) {
        session_.clear();
        terminal_.printOutput("Workspace cleared.\n");
      }
      if (ImGui::MenuItem("Clear Command Window", "clc")) {
        terminal_.clear();
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Preferences & Settings...", "Ctrl+,")) {
        showSettings_ = true;
      }
      if (ImGui::MenuItem("Reset Desktop Layout")) {
        firstLayout_ = true;
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("EDITOR")) {
      if (ImGui::MenuItem("Run Script", "F5")) {
        executeEditorCode();
      }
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
      if (ImGui::MenuItem("Dark Mode", nullptr, isDark)) {
        settings_.applyTheme(isDark ? UITheme::MatlabLight : UITheme::DarkMode, &editor_, &plot2d_, &plot3d_);
      }
      if (ImGui::MenuItem("Toggle 2D Grid", nullptr, plot2d_.showGrid)) {
        plot2d_.showGrid = !plot2d_.showGrid;
      }
      if (ImGui::MenuItem("Toggle 3D Grid", nullptr, plot3d_.showGrid)) {
        plot3d_.showGrid = !plot3d_.showGrid;
      }
      if (ImGui::MenuItem("Toggle 3D Box", nullptr, plot3d_.showBox)) {
        plot3d_.showBox = !plot3d_.showBox;
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Reset Desktop Layout")) {
        firstLayout_ = true;
      }
      ImGui::EndMenu();
    }

    // Direct Settings button
    if (ImGui::MenuItem(" Settings ")) {
      showSettings_ = true;
    }

    // Direct Run button
    if (ImGui::MenuItem(" Run (F5) ")) {
      executeEditorCode();
    }

    // Right-aligned status
    float statusWidth = 280.0f;
    ImGui::SameLine(ImGui::GetWindowWidth() - statusWidth);
    auto dev = backend::getDeviceInfo();
    ImGui::TextDisabled("GPU: %s", dev.hasCuda ? dev.deviceName.c_str() : "CPU Mode");

    ImGui::EndMenuBar();
  }
}

void App::drawWorkspace() {
  ImGui::Begin("Workspace");

  auto vars = session_.getWorkspaceVariables();

  ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                          ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                          ImGuiTableFlags_Sortable;

  if (ImGui::BeginTable("WorkspaceTable", 5, flags)) {
    ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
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

  ImGui::TextDisabled("Path: %s", currentPath.string().c_str());
  ImGui::Separator();

  for (const auto& entry : fs::directory_iterator(currentPath, ec)) {
    std::string filename = entry.path().filename().string();
    bool isDir = entry.is_directory();

    std::string label = (isDir ? "[DIR]  " : "       ") + filename;
    if (ImGui::Selectable(label.c_str())) {
      if (!isDir && entry.path().extension() == ".m") {
        std::ifstream f(entry.path());
        if (f.is_open()) {
          std::stringstream buf;
          buf << f.rdbuf();
          editor_.setText(buf.str());
        }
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

  terminal_.printOutput(">> run('editor.m')\n");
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

} // namespace openmat::ide
